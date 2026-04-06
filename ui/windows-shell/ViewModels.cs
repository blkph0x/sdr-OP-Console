using System.Collections.Generic;

namespace Sdr.WindowsShell.ViewModels;

public sealed class DeviceSessionViewModel
{
    public string SessionId { get; init; } = string.Empty;
    public string DeviceId { get; init; } = string.Empty;
    public double CenterFrequencyHz { get; set; }
    public double SampleRateSps { get; set; }
    public int PacketCount { get; set; }
    public int DetectionCount { get; set; }
    public int DroppedSamples { get; set; }
}

public sealed class DetectionEventViewModel
{
    public string DetectorId { get; init; } = string.Empty;
    public double FrequencyHz { get; init; }
    public float PowerDb { get; init; }
    public float Confidence { get; init; }
}

public sealed class OccupancyBinViewModel
{
    public double FrequencyHz { get; set; }
    public double BinFrequencyHz
    {
        get => FrequencyHz;
        set => FrequencyHz = value;
    }
    public int HitCount { get; set; }
    public float MeanPowerDb { get; set; }
}

public sealed class SessionWorkspaceViewModel
{
    public DeviceSessionViewModel Session { get; init; } = new();
    public IReadOnlyList<DetectionEventViewModel> Detections { get; init; } = new List<DetectionEventViewModel>();
    public IReadOnlyList<OccupancyBinViewModel> Occupancy { get; init; } = new List<OccupancyBinViewModel>();
}
