using System;
using System.Linq;
using Sdr.WindowsShell.Interop;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Services;

public sealed class DetectorGraphRepository
{
    public bool TrySave(string path, DetectorGraphViewModel graph)
    {
        try
        {
            var nativeGraph = new NativeDetectorBridge.DetectorGraphNative { Name = graph.Name, NodeCount = (UIntPtr)graph.Nodes.Count };
            var nodes = graph.Nodes.Select(p => new NativeDetectorBridge.DetectorPresetNative
            {
                Name = p.Name,
                DetectorId = p.DetectorId,
                Enabled = p.Enabled ? 1 : 0,
                ParameterCount = (UIntPtr)p.Parameters.Count,
            }).ToArray();
            var parameterCounts = graph.Nodes.Select(p => (UIntPtr)p.Parameters.Count).ToArray();
            var parameters = graph.Nodes.SelectMany(p => p.Parameters.Select(x => new NativeDetectorBridge.DetectorParameterNative
            {
                Key = x.Key,
                Value = x.Value.ToString("0.###"),
            })).ToArray();
            return NativeDetectorBridge.sdr_detector_graph_save(path, nativeGraph, nodes, parameters, parameterCounts, (UIntPtr)nodes.Length, (UIntPtr)parameters.Length) == 0;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
    }

    public bool TryLoad(string path, DetectorGraphViewModel graph)
    {
        try
        {
            var nodes = new NativeDetectorBridge.DetectorPresetNative[16];
            var parameters = new NativeDetectorBridge.DetectorParameterNative[64];
            var nodeParameterCounts = new UIntPtr[16];
            if (NativeDetectorBridge.sdr_detector_graph_load(path, out var nativeGraph, nodes, (UIntPtr)nodes.Length, parameters, (UIntPtr)parameters.Length, out var nodeCount, out var parameterCount, nodeParameterCounts) != 0)
            {
                return false;
            }

            graph.Name = nativeGraph.Name;
            graph.Nodes.Clear();
            var parameterOffset = 0;
            for (var i = 0; i < (int)nodeCount; ++i)
            {
                var node = new DetectorPresetViewModel { Name = nodes[i].Name, DetectorId = nodes[i].DetectorId, Enabled = nodes[i].Enabled != 0 };
                var count = (int)nodeParameterCounts[i];
                for (var p = 0; p < count && parameterOffset < (int)parameterCount; ++p, ++parameterOffset)
                {
                    _ = double.TryParse(parameters[parameterOffset].Value, out var value);
                    node.Parameters.Add(new DetectorParameterViewModel { Key = parameters[parameterOffset].Key, DisplayName = parameters[parameterOffset].Key, Value = value, Minimum = 0, Maximum = 100, Unit = string.Empty });
                }
                graph.Nodes.Add(node);
            }
            return true;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
    }
}
