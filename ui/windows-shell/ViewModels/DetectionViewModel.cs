namespace Sdr.WindowsShell.ViewModels;

public sealed class DetectionViewModel
{
    public string DetectionId { get; set; } = string.Empty;
    public string Label { get; set; } = string.Empty;
    public string DecoderName { get; set; } = string.Empty;
    public double FrequencyHz { get; set; }
    public double BandwidthHz { get; set; }
    public double Confidence { get; set; }
    public DateTime TimestampUtc { get; set; } = DateTime.UtcNow;
    public string Summary => string.IsNullOrWhiteSpace(Label) ? DetectionId : Label;
}
