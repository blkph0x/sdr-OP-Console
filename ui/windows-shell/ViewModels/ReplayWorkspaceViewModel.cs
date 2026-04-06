using System.Collections.ObjectModel;

namespace Sdr.WindowsShell.ViewModels;

public sealed class ReplayDetectionRowViewModel
{
    public string DetectorId { get; init; } = string.Empty;
    public ulong FrameIndex { get; init; }
    public double FrequencyHz { get; init; }
    public float PowerDb { get; init; }
    public float ThresholdDb { get; init; }
    public float SnrDb { get; init; }
    public float Confidence { get; init; }
}

public sealed class ReplayWorkspaceViewModel
{
    public string SessionId { get; set; } = string.Empty;
    public string DeviceId { get; set; } = string.Empty;
    public ObservableCollection<ReplayDetectionRowViewModel> Detections { get; } = new();
    public ObservableCollection<OccupancyBinViewModel> Occupancy { get; } = new();
}
