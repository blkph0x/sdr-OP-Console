namespace Sdr.WindowsShell.ViewModels;

public sealed class SessionReportBundleViewModel
{
    public string SessionId { get; set; } = string.Empty;
    public string OutputDirectory { get; set; } = string.Empty;
    public string AnnotationPath { get; set; } = string.Empty;
    public bool LastExportSucceeded { get; set; }
}
