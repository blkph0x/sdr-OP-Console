using System;
using Sdr.WindowsShell.Rendering;
using Sdr.WindowsShell.Services;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell;

internal static class DemoBootstrap
{
    public static void Run()
    {
        var detectorVm = new DetectorConfigurationViewModel
        {
            DetectorId = "ca_cfar",
            DisplayName = "CA-CFAR",
            Enabled = true,
        };
        detectorVm.Parameters.Add(new DetectorParameterViewModel { Key = "threshold_offset_db", DisplayName = "Threshold Offset", Value = 8, Minimum = 0, Maximum = 30, Unit = "dB" });

        var presetVm = new DetectorPresetViewModel { Name = "Airband Preset", DetectorId = "ca_cfar", Enabled = true };
        presetVm.Parameters.Add(new DetectorParameterViewModel { Key = "threshold_offset_db", DisplayName = "Threshold Offset", Value = 8, Minimum = 0, Maximum = 30, Unit = "dB" });
        presetVm.Parameters.Add(new DetectorParameterViewModel { Key = "guard_cells", DisplayName = "Guard Cells", Value = 2, Minimum = 0, Maximum = 8, Unit = string.Empty });

        var dashboardVm = new ReportDashboardViewModel();
        var replayVm = new ReplayWorkspaceViewModel();
        var analyticsRepository = new AnalyticsRepository();
        var presetRepository = new DetectorPresetRepository();
        using var sessionRepository = new SessionControlRepository();
        var liveMonitor = new LiveMonitorService(sessionRepository);

        if (!analyticsRepository.TryLoadDashboard("session_data.db", dashboardVm))
        {
            dashboardVm.Sessions.Add(new DashboardSessionRowViewModel { SessionId = "demo-session", DeviceId = "rtl-001", EventCount = 24, OccupancyBins = 7, FrequencySpanText = "98.500–98.700 MHz" });
            dashboardVm.DetectorTrends.Add(new DashboardDetectorTrendViewModel { DetectorId = "ca_cfar", EventCount = 18, MeanFrequencyText = "98.612 MHz", MeanSnrText = "17.4 dB" });
            dashboardVm.TopOccupancy.Add(new DashboardOccupancyRowViewModel { BinFrequencyText = "98.612 MHz", HitCount = 9, MeanPowerText = "-31.2 dB" });
        }

        analyticsRepository.TryLoadReplayWorkspace("session_data.db", dashboardVm.Sessions.Count > 0 ? dashboardVm.Sessions[0].SessionId : "demo-session", replayVm);
        _ = presetRepository.TrySave("airband_detector_preset.txt", presetVm);
        _ = presetRepository.TryLoad("airband_detector_preset.txt", presetVm);

        var selectedDevice = sessionRepository.ChooseBestDevice();
        var liveVm = new LiveSessionViewModel
        {
            DeviceId = selectedDevice.DeviceId,
            CenterFrequencyHz = selectedDevice.Backend == "hackrf" ? 433_920_000 : 100_000_000,
            SampleRateSps = selectedDevice.Backend == "hackrf" ? 10_000_000 : 2_048_000,
            BandwidthHz = selectedDevice.Backend == "hackrf" ? 8_000_000 : 2_000_000,
        };

        if (sessionRepository.TryCreatePreferredSession(selectedDevice, liveVm.CenterFrequencyHz, liveVm.SampleRateSps, liveVm.BandwidthHz, 4096) && sessionRepository.Start())
        {
            liveVm.IsRunning = true;
            sessionRepository.ClearScanPlan();
            sessionRepository.AddScanRange(100_000_000, 100_400_000, 200_000, 2);
            var nextTarget = sessionRepository.StepScan();
            if (nextTarget is not null)
            {
                liveVm.ScanPlan.Add(nextTarget);
                liveVm.CenterFrequencyHz = nextTarget.CenterFrequencyHz;
            }
            sessionRepository.ApplyDetectorPresetFile("airband_detector_preset.txt");
            liveMonitor.Refresh(liveVm);
            sessionRepository.Stop();
        }

        Console.WriteLine("Windows shell bootstrap placeholder.");
        Console.WriteLine($"Detector VM: {detectorVm.DisplayName}, params={detectorVm.Parameters.Count}");
        Console.WriteLine($"Preset VM: {presetVm.Name}, params={presetVm.Parameters.Count}");
        Console.WriteLine($"Dashboard sessions: {dashboardVm.Sessions.Count}, trends={dashboardVm.DetectorTrends.Count}, occupancy={dashboardVm.TopOccupancy.Count}");
        Console.WriteLine($"Replay workspace: session={replayVm.SessionId}, detections={replayVm.Detections.Count}, occupancy={replayVm.Occupancy.Count}");
        Console.WriteLine($"Live session: running={liveVm.IsRunning}, packetSamples={liveVm.LastPacket?.SampleCount ?? 0}, totalSamples={liveVm.Snapshot?.TotalSamplesRead ?? 0}, spectrumBins={liveVm.Spectrum?.PowerDb.Count ?? 0}, waterfallRows={liveVm.WaterfallRows.Count}, activePreset={liveVm.ActiveDetectorPreset?.Name ?? "none"}");
        Console.WriteLine(AsciiSpectrumRenderer.RenderSpectrum(liveVm.Spectrum));
        Console.WriteLine(AsciiSpectrumRenderer.RenderWaterfall(liveVm));
    }
}
