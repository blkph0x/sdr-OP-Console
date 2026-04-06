namespace Sdr.WindowsShell.ViewModels;

public sealed class TrunkingBridgeSystemSummaryViewModel
{
    public string Protocol { get; set; } = string.Empty;
    public string SystemLabel { get; set; } = string.Empty;
    public string SiteLabel { get; set; } = string.Empty;
    public string Detail { get; set; } = string.Empty;
}

public sealed class TrunkingActivityRowViewModel
{
    public string Protocol { get; set; } = string.Empty;
    public string Talkgroup { get; set; } = string.Empty;
    public string SourceUnit { get; set; } = string.Empty;
    public string Channel { get; set; } = string.Empty;
    public uint EventCount { get; set; }
    public string LastEventKind { get; set; } = string.Empty;
}

public sealed class RadioActivityRowViewModel
{
    public string Protocol { get; set; } = string.Empty;
    public string RadioId { get; set; } = string.Empty;
    public string LastTalkgroup { get; set; } = string.Empty;
    public string LastChannel { get; set; } = string.Empty;
    public uint EventCount { get; set; }
    public string LastEventKind { get; set; } = string.Empty;
}

public sealed class FollowTransitionViewModel
{
    public string Protocol { get; set; } = string.Empty;
    public string FromTarget { get; set; } = string.Empty;
    public string ToTarget { get; set; } = string.Empty;
    public string FrequencyMHz { get; set; } = string.Empty;
    public string Reason { get; set; } = string.Empty;
}
