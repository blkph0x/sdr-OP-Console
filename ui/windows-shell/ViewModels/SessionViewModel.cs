namespace Sdr.WindowsShell.ViewModels;

public sealed class SessionViewModel
{
    public string SessionId { get; set; } = string.Empty;
    public string Title { get; set; } = string.Empty;
    public string SourceName { get; set; } = string.Empty;
    public string Status { get; set; } = "Idle";
    public DateTime StartedUtc { get; set; } = DateTime.UtcNow;
    public DateTime? EndedUtc { get; set; }
    public int DetectionCount { get; set; }
    public string Summary => string.IsNullOrWhiteSpace(Title) ? SessionId : Title;
}
