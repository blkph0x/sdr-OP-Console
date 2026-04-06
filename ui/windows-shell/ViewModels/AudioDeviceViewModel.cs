namespace Sdr.WindowsShell.ViewModels
{
    public sealed class AudioDeviceViewModel
    {
        public string Id { get; set; } = string.Empty;
        public string Name { get; set; } = string.Empty;
        public bool IsDefault { get; set; }
        public bool IsVirtual { get; set; }
    }
}
