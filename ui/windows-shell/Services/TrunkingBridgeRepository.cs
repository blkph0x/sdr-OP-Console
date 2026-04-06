using System;
using Sdr.WindowsShell.Interop;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Services;

public sealed class TrunkingBridgeRepository
{
    public bool TryBuildDemoSnapshot()
    {
        try
        {
            return NativeTrunkingBridge.sdr_trunking_build_demo_snapshot() == 0;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
    }

    public TrunkingBridgeSystemSummaryViewModel[] GetSystemSummaries(int maxRows = 8)
    {
        try
        {
            var rows = new NativeTrunkingBridge.TrunkingSystemSummaryNative[maxRows];
            if (NativeTrunkingBridge.sdr_trunking_copy_system_summary(rows, (UIntPtr)rows.Length, out var count) != 0)
            {
                return Array.Empty<TrunkingBridgeSystemSummaryViewModel>();
            }
            var result = new TrunkingBridgeSystemSummaryViewModel[(int)count];
            for (var i = 0; i < result.Length; ++i)
            {
                result[i] = new TrunkingBridgeSystemSummaryViewModel
                {
                    Protocol = rows[i].Protocol,
                    SystemLabel = rows[i].SystemLabel,
                    SiteLabel = rows[i].SiteLabel,
                    Detail = rows[i].Detail,
                };
            }
            return result;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<TrunkingBridgeSystemSummaryViewModel>();
        }
    }

    public TrunkingActivityRowViewModel[] GetTalkgroupActivity(int maxRows = 64)
    {
        try
        {
            var rows = new NativeTrunkingBridge.TrunkingActivityRowNative[maxRows];
            if (NativeTrunkingBridge.sdr_trunking_copy_activity_rows(rows, (UIntPtr)rows.Length, out var count) != 0)
            {
                return Array.Empty<TrunkingActivityRowViewModel>();
            }
            var result = new TrunkingActivityRowViewModel[(int)count];
            for (var i = 0; i < result.Length; ++i)
            {
                result[i] = new TrunkingActivityRowViewModel
                {
                    Protocol = rows[i].Protocol,
                    Talkgroup = rows[i].Talkgroup,
                    SourceUnit = rows[i].SourceUnit,
                    Channel = rows[i].Channel,
                    EventCount = rows[i].EventCount,
                    LastEventKind = rows[i].LastEventKind,
                };
            }
            return result;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<TrunkingActivityRowViewModel>();
        }
    }

    public RadioActivityRowViewModel[] GetRadioActivity(int maxRows = 64)
    {
        try
        {
            var rows = new NativeTrunkingBridge.RadioActivityRowNative[maxRows];
            if (NativeTrunkingBridge.sdr_trunking_copy_radio_activity_rows(rows, (UIntPtr)rows.Length, out var count) != 0)
            {
                return Array.Empty<RadioActivityRowViewModel>();
            }
            var result = new RadioActivityRowViewModel[(int)count];
            for (var i = 0; i < result.Length; ++i)
            {
                result[i] = new RadioActivityRowViewModel
                {
                    Protocol = rows[i].Protocol,
                    RadioId = rows[i].RadioId,
                    LastTalkgroup = rows[i].LastTalkgroup,
                    LastChannel = rows[i].LastChannel,
                    EventCount = rows[i].EventCount,
                    LastEventKind = rows[i].LastEventKind,
                };
            }
            return result;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<RadioActivityRowViewModel>();
        }
    }

    public FollowTransitionViewModel[] GetFollowTransitions(int maxRows = 64)
    {
        try
        {
            var rows = new NativeTrunkingBridge.TrunkingFollowTransitionNative[maxRows];
            if (NativeTrunkingBridge.sdr_trunking_copy_follow_transitions(rows, (UIntPtr)rows.Length, out var count) != 0)
            {
                return Array.Empty<FollowTransitionViewModel>();
            }
            var result = new FollowTransitionViewModel[(int)count];
            for (var i = 0; i < result.Length; ++i)
            {
                result[i] = new FollowTransitionViewModel
                {
                    Protocol = rows[i].Protocol,
                    FromTarget = rows[i].FromTarget,
                    ToTarget = rows[i].ToTarget,
                    FrequencyMHz = rows[i].FrequencyMhz,
                    Reason = rows[i].Reason,
                };
            }
            return result;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<FollowTransitionViewModel>();
        }
    }
}
