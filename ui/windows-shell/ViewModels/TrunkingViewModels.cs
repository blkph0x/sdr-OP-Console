namespace Sdr.WindowsShell.ViewModels;

public static class TrunkingProtocolNames
{
    public static string ToDisplayName(int protocolKind) => protocolKind switch
    {
        1 => "P25",
        2 => "Connect Plus",
        3 => "Capacity Max",
        _ => "Unknown",
    };
}
