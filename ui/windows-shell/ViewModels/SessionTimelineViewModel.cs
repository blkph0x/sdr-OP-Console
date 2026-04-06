namespace Sdr.WindowsShell.ViewModels;

public sealed class SessionTimelineRowViewModel
{
    public ulong FrameIndex { get; init; }
    public string DetectorId { get; init; } = string.Empty;
    public double FrequencyHz { get; init; }
    public float PowerDb { get; init; }
    public float ThresholdDb { get; init; }
    public float SnrDb { get; init; }
    public float Confidence { get; init; }
}

public sealed class ReportExportPreviewViewModel
{
    public string MarkdownPreview { get; set; } = string.Empty;
}
