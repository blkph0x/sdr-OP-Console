using System;
using System.Collections.Generic;
using Sdr.WindowsShell.Interop;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Services;

public sealed class AnalyticsRepository
{
    public bool TryLoadDashboard(string sqlitePath, ReportDashboardViewModel dashboard)
    {
        ArgumentNullException.ThrowIfNull(sqlitePath);
        ArgumentNullException.ThrowIfNull(dashboard);

        try
        {
            var sessionRows = new NativeAnalyticsBridge.SessionSummaryNative[64];
            var trendRows = new NativeAnalyticsBridge.DetectorTrendNative[64];
            var occupancyRows = new NativeAnalyticsBridge.OccupancyRowNative[64];

            if (NativeAnalyticsBridge.QuerySessionSummaries(sqlitePath, sessionRows, (nuint)sessionRows.Length, out var sessionCount) != 0) return false;
            if (NativeAnalyticsBridge.QueryDetectorTrends(sqlitePath, trendRows, (nuint)trendRows.Length, out var trendCount) != 0) return false;
            if (NativeAnalyticsBridge.QueryTopOccupancy(sqlitePath, occupancyRows, (nuint)occupancyRows.Length, out var occupancyCount) != 0) return false;

            dashboard.Sessions.Clear();
            dashboard.DetectorTrends.Clear();
            dashboard.TopOccupancy.Clear();

            for (var i = 0; i < (int)sessionCount; i++)
            {
                var row = sessionRows[i];
                dashboard.Sessions.Add(new DashboardSessionRowViewModel
                {
                    SessionId = row.SessionId,
                    DeviceId = row.DeviceId,
                    EventCount = (int)row.EventCount,
                    OccupancyBins = (int)row.OccupancyBins,
                    FrequencySpanText = $"{FormatMHz(row.MinFrequencyHz)}–{FormatMHz(row.MaxFrequencyHz)} MHz"
                });
            }

            for (var i = 0; i < (int)trendCount; i++)
            {
                var row = trendRows[i];
                dashboard.DetectorTrends.Add(new DashboardDetectorTrendViewModel
                {
                    DetectorId = row.DetectorId,
                    EventCount = (int)row.EventCount,
                    MeanFrequencyText = $"{FormatMHz(row.MeanFrequencyHz)} MHz",
                    MeanSnrText = $"{row.MeanSnrDb:F1} dB"
                });
            }

            for (var i = 0; i < (int)occupancyCount; i++)
            {
                var row = occupancyRows[i];
                dashboard.TopOccupancy.Add(new DashboardOccupancyRowViewModel
                {
                    BinFrequencyText = $"{FormatMHz(row.BinFrequencyHz)} MHz",
                    HitCount = (int)row.HitCount,
                    MeanPowerText = $"{row.MeanPowerDb:F1} dB"
                });
            }

            return true;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
        catch (EntryPointNotFoundException)
        {
            return false;
        }
    }

    public bool TryLoadReplayWorkspace(string sqlitePath, string sessionId, ReplayWorkspaceViewModel workspace)
    {
        ArgumentNullException.ThrowIfNull(sqlitePath);
        ArgumentNullException.ThrowIfNull(sessionId);
        ArgumentNullException.ThrowIfNull(workspace);

        try
        {
            var detections = new NativeAnalyticsBridge.ReplayDetectionNative[512];
            var occupancy = new NativeAnalyticsBridge.OccupancyRowNative[128];
            if (NativeAnalyticsBridge.LoadReplayWorkspace(
                    sqlitePath,
                    sessionId,
                    out var session,
                    detections,
                    (nuint)detections.Length,
                    out var detectionCount,
                    occupancy,
                    (nuint)occupancy.Length,
                    out var occupancyCount) != 0)
            {
                return false;
            }

            workspace.SessionId = session.SessionId;
            workspace.DeviceId = session.DeviceId;
            workspace.Detections.Clear();
            workspace.Occupancy.Clear();

            for (var i = 0; i < (int)detectionCount; i++)
            {
                var row = detections[i];
                workspace.Detections.Add(new ReplayDetectionRowViewModel
                {
                    DetectorId = row.DetectorId,
                    FrameIndex = row.FrameIndex,
                    FrequencyHz = row.FrequencyHz,
                    PowerDb = (float)row.PowerDb,
                    ThresholdDb = (float)row.ThresholdDb,
                    SnrDb = (float)row.SnrDb,
                    Confidence = (float)row.Confidence,
                });
            }

            for (var i = 0; i < (int)occupancyCount; i++)
            {
                var row = occupancy[i];
                workspace.Occupancy.Add(new OccupancyBinViewModel
                {
                    BinFrequencyHz = row.BinFrequencyHz,
                    HitCount = (int)row.HitCount,
                    MeanPowerDb = (float)row.MeanPowerDb,
                });
            }

            return true;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
        catch (EntryPointNotFoundException)
        {
            return false;
        }
    }

    public bool TryLoadSessionTimeline(string sqlitePath, string sessionId, ReportDashboardViewModel dashboard)
    {
        ArgumentNullException.ThrowIfNull(sqlitePath);
        ArgumentNullException.ThrowIfNull(sessionId);
        ArgumentNullException.ThrowIfNull(dashboard);

        try
        {
            var rows = new NativeAnalyticsBridge.SessionTimelineNative[512];
            if (NativeAnalyticsBridge.QuerySessionTimeline(sqlitePath, sessionId, rows, (nuint)rows.Length, out var count) != 0) return false;

            dashboard.SessionTimeline.Clear();
            for (var i = 0; i < (int)count; i++)
            {
                dashboard.SessionTimeline.Add(new SessionTimelineRowViewModel
                {
                    FrameIndex = rows[i].FrameIndex,
                    DetectorId = rows[i].DetectorId,
                    FrequencyHz = rows[i].FrequencyHz,
                    PowerDb = (float)rows[i].PowerDb,
                    ThresholdDb = (float)rows[i].ThresholdDb,
                    SnrDb = (float)rows[i].SnrDb,
                    Confidence = (float)rows[i].Confidence,
                });
            }
            return true;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
        catch (EntryPointNotFoundException)
        {
            return false;
        }
    }

    private static string FormatMHz(double hz) => (hz / 1_000_000.0).ToString("F3");
}
