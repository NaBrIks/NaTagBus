// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Oleg Kozhevnikov

using System.Globalization;
using NaTagBus;

static void Assert(bool cond, string msg)
{
    if (!cond) throw new InvalidOperationException("ASSERT FAILED: " + msg);
}

var ts = DateTimeOffset.FromUnixTimeMilliseconds(1766000000123L);

// 1. MQTT path & wildcard filtering
Assert(MqttTagPath.BuildTag("obs1", "Mic/Aux+2#") == "obs1/Mic_Aux_2_", "SanitizeSegment");
Assert(MqttTagPath.MatchesFilter("obs1/+", "obs1/Mic 2"), "+ wildcard match");
Assert(MqttTagPath.MatchesFilter("#", "obs1/Mic 2"), "# wildcard match");
Assert(MqttTagPath.MatchesFilter("Mic 2", "obs1/Mic 2"), "Bare leaf match");
Assert(!MqttTagPath.MatchesFilter("obs2/+", "obs1/Mic 2"), "Mismatch prefix");

var cmdFrame = TagFrame.Single(
    "obs1/Mic 2",
    StandardTagFields.Vol,
    TagFieldValue.FromNumber(-6.5, SignalUnit.Db),
    TagIntent.Command,
    seq: 42,
    quality: SignalQuality.Good,
    timestamp: ts);

var mqtt = MqttTagPath.ToMqttTopics(cmdFrame.Entries[0]);
Assert(mqtt.Count == 1 && mqtt[0].Topic == "obs1/Mic 2/vol/set" && mqtt[0].Payload == "-6.5", "ToMqttTopics /set");

var parsedMqtt = MqttTagPath.FromMqttTopic("obs1/Mic 2/vol/set", "-6.5");
Assert(parsedMqtt.Tag == "obs1/Mic 2" && parsedMqtt.Intent == TagIntent.Command
    && parsedMqtt.Fields["vol"].NumberValue == -6.5, "FromMqttTopic roundtrip");

// 2. Command CBOR round-trip (includes IEEE 754 binary16 canonical half-float for -6.5!)
var cmdBytes = TagFrameCborCodec.Encode(cmdFrame);
var cmdHex = Convert.ToHexString(cmdBytes).ToLowerInvariant();
var cmdDecoded = TagFrameCborCodec.Decode(cmdBytes);
Assert(cmdDecoded.Timestamp.ToUnixTimeMilliseconds() == 1766000000123L, "Timestamp preserved");
Assert(cmdDecoded.Entries.Count == 1, "Single entry");
Assert(cmdDecoded.Entries[0].Tag == "obs1/Mic 2", "Tag decoded");
Assert(cmdDecoded.Entries[0].Seq == 42, "Seq decoded");
Assert(cmdDecoded.Entries[0].Intent == TagIntent.Command, "Intent decoded");
Assert(cmdDecoded.Entries[0].Fields["vol"].Unit == SignalUnit.Db, "Db unit preserved on half-float");
Assert(Math.Abs(cmdDecoded.Entries[0].Fields["vol"].NumberValue - (-6.5)) < 0.001, "-6.5 decoded");

// 3. Batch frame with 5.1 Surround meter, DMX universe, vector, alias table, and custom UTF-8 key
var aliases = new TagAliasTable();
aliases.Bind(7, "dmx1/univ1");

var meterReading = new AudioMeterReading(
[
    new AudioChannelMeter(-18.25f, -6.50f, -12.00f),
    new AudioChannelMeter(-19.00f, -7.25f, -13.00f),
    new AudioChannelMeter(-24.50f, -14.00f, -18.00f),
    new AudioChannelMeter(-30.00f, -21.00f, -24.00f),
    new AudioChannelMeter(-36.00f, -28.00f, -31.00f),
    new AudioChannelMeter(-35.50f, -27.50f, -30.50f),
], AudioChannelLayout.Surround51);

var dmxBytes = new byte[512];
dmxBytes[0] = 0xAA;
dmxBytes[511] = 0x55;

var batchFrame = new TagFrame(
[
    new TagEntry
    {
        Tag = "davinci1/Fairlight_Master",
        Seq = 1001,
        Intent = TagIntent.State,
        Quality = SignalQuality.Good,
        Fields = new Dictionary<string, TagFieldValue>(StringComparer.Ordinal)
        {
            [StandardTagFields.Meter] = TagFieldValue.FromMeter(meterReading),
            [StandardTagFields.Vol] = TagFieldValue.FromNumber(-12.25, SignalUnit.Db),
            [StandardTagFields.Mute] = TagFieldValue.FromBool(false),
            ["sceneName"] = TagFieldValue.FromText("Studio Mix"),
        },
    },
    new TagEntry
    {
        Tag = "dmx1/univ1",
        Seq = 1002,
        Intent = TagIntent.Command,
        Quality = SignalQuality.Good,
        Fields = new Dictionary<string, TagFieldValue>(StringComparer.Ordinal)
        {
            [StandardTagFields.Dmx] = TagFieldValue.FromBytes(dmxBytes, SignalUnit.Dmx8),
            [StandardTagFields.Vec] = TagFieldValue.FromVector([0.25f, 0.50f, 1.0f]),
        },
    },
], ts);

var batchEncoded = TagFrameCborCodec.Encode(batchFrame, aliases);
var batchHex = Convert.ToHexString(batchEncoded).ToLowerInvariant();
var batchDecoded = TagFrameCborCodec.Decode(batchEncoded, aliases);

Assert(batchDecoded.Entries.Count == 2, "Batch count 2");
var e0 = batchDecoded.Entries[0];
Assert(e0.Tag == "davinci1/Fairlight_Master", "Entry0 tag");
Assert(e0.Fields["meter"].MeterValue?.Layout == AudioChannelLayout.Surround51, "Surround51 layout");
Assert(e0.Fields["meter"].MeterValue?.Channels.Length == 6, "6 channels");
Assert(Math.Abs(e0.Fields["meter"].MeterValue!.Channels[0].RmsDb - (-18.25f)) < 0.02f, "Ch0 rms");
Assert(e0.Fields["mute"].BoolValue == false, "Mute false");
Assert(e0.Fields["sceneName"].TextValue == "Studio Mix", "Custom string key");

var e1 = batchDecoded.Entries[1];
Assert(e1.Tag == "dmx1/univ1", "Alias 7 decoded");
Assert(e1.Fields["dmx"].BytesValue?.Length == 512 && e1.Fields["dmx"].BytesValue![511] == 0x55, "DMX 512 bytes");
Assert(e1.Fields["vec"].VectorValue?.Length == 3 && Math.Abs(e1.Fields["vec"].VectorValue![1] - 0.5f) < 0.001f, "Vector3");

// 4. Verify contracts/test-vectors-v1.json when bundled alongside test executable
var vecPath = Path.Combine(AppContext.BaseDirectory, "contracts", "test-vectors-v1.json");
if (File.Exists(vecPath))
{
    var json = File.ReadAllText(vecPath);
    Assert(json.Contains(cmdHex, StringComparison.OrdinalIgnoreCase), "Golden cmd vector matches");
    Assert(json.Contains(batchHex, StringComparison.OrdinalIgnoreCase), "Golden batch vector matches");
}

if (args.Contains("--print-vectors"))
{
    Console.WriteLine("CMD_HEX=" + cmdHex);
    Console.WriteLine("BATCH_HEX=" + batchHex);
}

Console.WriteLine($"NaTagBus .NET tests PASSED (cmdBytes={cmdBytes.Length}, batchBytes={batchEncoded.Length}).");
