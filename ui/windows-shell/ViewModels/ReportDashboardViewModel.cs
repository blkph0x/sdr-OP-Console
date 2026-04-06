using System.Collections.ObjectModel;

namespace Sdr.WindowsShell.ViewModels;

public sealed class DashboardSessionRowViewModel
{
    public string SessionId { get; init; } = string.Empty;
    public string DeviceId { get; init; } = string.Empty;
    public int EventCount { get; init; }
    public int OccupancyBins { get; init; }
    public string FrequencySpanText { get; init; } = string.Empty;
}

public sealed class DashboardDetectorTrendViewModel
{
    public string DetectorId { get; init; } = string.Empty;
    public int EventCount { get; init; }
    public string MeanFrequencyText { get; init; } = string.Empty;
    public string MeanSnrText { get; init; } = string.Empty;
}

public sealed class DashboardOccupancyRowViewModel
{
    public string BinFrequencyText { get; init; } = string.Empty;
    public int HitCount { get; init; }
    public string MeanPowerText { get; init; } = string.Empty;
}

public sealed class ReportDashboardViewModel
{
    public ObservableCollection<DashboardSessionRowViewModel> Sessions { get; } = new();
    public ObservableCollection<DashboardDetectorTrendViewModel> DetectorTrends { get; } = new();
    public ObservableCollection<DashboardOccupancyRowViewModel> TopOccupancy { get; } = new();
    public ObservableCollection<SessionTimelineRowViewModel> SessionTimeline { get; } = new();
    public ReportExportPreviewViewModel ReportPreview { get; } = new();
}
