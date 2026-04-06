using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Runtime.CompilerServices;

namespace Sdr.WindowsShell.ViewModels;

public sealed class LiveSessionViewModel : INotifyPropertyChanged
{
    private string _deviceId = string.Empty;
    private double _centerFrequencyHz;
    private double _sampleRateSps;
    private double _bandwidthHz;
    private bool _isRunning;
    private SessionSnapshotViewModel? _snapshot;
    private SessionPacketViewModel? _lastPacket;
    private SpectrumFrameViewModel? _spectrum;

    public event PropertyChangedEventHandler? PropertyChanged;
    private void OnPropertyChanged([CallerMemberName] string? name = null) => PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));

    public string DeviceId { get => _deviceId; set { if (_deviceId != value) { _deviceId = value; OnPropertyChanged(); } } }
    public double CenterFrequencyHz { get => _centerFrequencyHz; set { if (_centerFrequencyHz != value) { _centerFrequencyHz = value; OnPropertyChanged(); } } }
    public double SampleRateSps { get => _sampleRateSps; set { if (_sampleRateSps != value) { _sampleRateSps = value; OnPropertyChanged(); } } }
    public double BandwidthHz { get => _bandwidthHz; set { if (_bandwidthHz != value) { _bandwidthHz = value; OnPropertyChanged(); } } }
    public bool IsRunning { get => _isRunning; set { if (_isRunning != value) { _isRunning = value; OnPropertyChanged(); } } }
    public SessionSnapshotViewModel? Snapshot { get => _snapshot; set { _snapshot = value; OnPropertyChanged(); } }
    public SessionPacketViewModel? LastPacket { get => _lastPacket; set { _lastPacket = value; OnPropertyChanged(); } }
    public SpectrumFrameViewModel? Spectrum { get => _spectrum; set { _spectrum = value; OnPropertyChanged(); } }
    public ObservableCollection<WaterfallRowViewModel> WaterfallRows { get; } = new();
    public ObservableCollection<ScanTargetViewModel> ScanPlan { get; } = new();
    public ActiveDetectorPresetViewModel? ActiveDetectorPreset { get; set; }
    public LiveDetectionSummaryViewModel? DetectionSummary { get; set; }
    public ThresholdTraceViewModel? ActiveThresholdTrace { get; set; }
    public ObservableCollection<LiveDetectionEventRowViewModel> LiveEvents { get; } = new();
    public ObservableCollection<MarkerOverlayViewModel> MarkerOverlays { get; } = new();
    public ObservableCollection<HistoricalDetectionEventRowViewModel> EventHistory { get; } = new();
    public ObservableCollection<AnnotationViewModel> Annotations { get; } = new();
    public TrunkingSystemSummaryViewModel? TrunkingSystem { get; set; }
    public TrunkingFollowStatusViewModel? TrunkingFollowStatus { get; set; }
    public ObservableCollection<TrunkingGrantEventViewModel> TrunkingGrants { get; } = new();
    public ObservableCollection<TalkgroupActivityViewModel> TalkgroupActivity { get; } = new();
    public ObservableCollection<TrunkingBridgeSystemSummaryViewModel> TrunkingBridgeSystems { get; } = new();
    public ObservableCollection<TrunkingActivityRowViewModel> TrunkingBridgeActivity { get; } = new();
    public ObservableCollection<RadioActivityRowViewModel> TrunkingBridgeRadioActivity { get; } = new();
    public ObservableCollection<FollowTransitionViewModel> TrunkingBridgeFollowTransitions { get; } = new();
}


public sealed class TrunkingSystemSummaryViewModel
{
    public int ProtocolKind { get; set; }
    public string SystemId { get; set; } = string.Empty;
    public string SiteId { get; set; } = string.Empty;
    public ulong GrantCount { get; set; }
    public ulong TalkgroupCount { get; set; }
    public double LastControlFrequencyHz { get; set; }
}

public sealed class TrunkingGrantEventViewModel
{
    public int ProtocolKind { get; set; }
    public string SystemId { get; set; } = string.Empty;
    public string SiteId { get; set; } = string.Empty;
    public uint TalkgroupId { get; set; }
    public uint SourceId { get; set; }
    public double ChannelFrequencyHz { get; set; }
    public bool IsVoiceGrant { get; set; }
    public ulong Sequence { get; set; }
}

public sealed class TrunkingFollowStatusViewModel
{
    public bool IsFollowing { get; set; }
    public uint TalkgroupId { get; set; }
    public double ChannelFrequencyHz { get; set; }
    public string Mode { get; set; } = string.Empty;
}

public sealed class TalkgroupActivityViewModel
{
    public uint TalkgroupId { get; set; }
    public ulong GrantCount { get; set; }
    public double LastChannelFrequencyHz { get; set; }
    public bool ActiveVoice { get; set; }
}

public sealed class HistoricalDetectionEventRowViewModel
{
    public ulong FrameIndex { get; set; }
    public string DetectorId { get; set; } = string.Empty;
    public double AbsoluteFrequencyHz { get; set; }
    public float PowerDb { get; set; }
    public float Confidence { get; set; }
}

public sealed class AnnotationViewModel
{
    public ulong AnnotationId { get; set; }
    public ulong FrameIndex { get; set; }
    public string Label { get; set; } = string.Empty;
    public string Note { get; set; } = string.Empty;
    public double FrequencyHz { get; set; }
    public ulong BinIndex { get; set; }
    public float PowerDb { get; set; }
}


public sealed class LiveDetectionEventRowViewModel
{
    public string DetectorId { get; set; } = string.Empty;
    public ulong BinIndex { get; set; }
    public double AbsoluteFrequencyHz { get; set; }
    public float PowerDb { get; set; }
    public float ThresholdDb { get; set; }
    public float SnrDb { get; set; }
    public float Confidence { get; set; }
}

public sealed class MarkerOverlayViewModel
{
    public string Label { get; set; } = string.Empty;
    public int MarkerType { get; set; }
    public ulong BinIndex { get; set; }
    public double FrequencyHz { get; set; }
    public float PowerDb { get; set; }
}


public sealed class ActiveDetectorPresetViewModel
{
    public string Name { get; set; } = string.Empty;
    public string DetectorId { get; set; } = string.Empty;
    public bool Enabled { get; set; }
    public ulong ParameterCount { get; set; }
}


public sealed class SessionSnapshotViewModel
{
    public string DeviceId { get; set; } = string.Empty;
    public int State { get; set; }
    public ulong TotalSamplesRead { get; set; }
    public ulong PacketCount { get; set; }
    public ulong DroppedSamplesTotal { get; set; }
    public ulong OverflowCount { get; set; }
    public ulong LastHardwareTimestamp { get; set; }
    public ulong RestartCount { get; set; }
}

public sealed class SessionPacketViewModel
{
    public ulong PacketSequence { get; set; }
    public ulong FirstSampleTimestamp { get; set; }
    public ulong LastSampleTimestamp { get; set; }
    public ulong SampleCount { get; set; }
    public ulong DroppedSamples { get; set; }
    public bool Overflowed { get; set; }
}

public sealed class ScanTargetViewModel
{
    public double CenterFrequencyHz { get; set; }
    public ulong DwellFrames { get; set; }
}

public sealed class SpectrumFrameViewModel
{
    public double CenterFrequencyHz { get; set; }
    public double SampleRateSps { get; set; }
    public double BinWidthHz { get; set; }
    public ulong FftSize { get; set; }
    public ulong PeakBin { get; set; }
    public float MeanNoiseFloorDb { get; set; }
    public float MedianNoiseFloorDb { get; set; }
    public ObservableCollection<float> PowerDb { get; } = new();
}

public sealed class WaterfallRowViewModel
{
    public ObservableCollection<float> PowerDb { get; } = new();
}

public sealed class LiveDetectionSummaryViewModel
{
    public ulong EventCount { get; set; }
    public ulong TraceCount { get; set; }
    public double StrongestFrequencyHz { get; set; }
    public float StrongestPowerDb { get; set; }
    public float StrongestConfidence { get; set; }
}

public sealed class ThresholdTraceViewModel
{
    public string DetectorId { get; set; } = string.Empty;
    public ObservableCollection<float> ThresholdDb { get; } = new();
}
