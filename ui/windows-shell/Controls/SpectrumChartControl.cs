using System.Collections.Generic;
using System.Collections.Specialized;
using System.Linq;
using System.Windows;
using System.Windows.Media;

namespace Sdr.WindowsShell.Controls;

public sealed class SpectrumChartControl : FrameworkElement
{
    public static readonly DependencyProperty SamplesProperty = DependencyProperty.Register(
        nameof(Samples), typeof(IEnumerable<float>), typeof(SpectrumChartControl),
        new FrameworkPropertyMetadata(null, FrameworkPropertyMetadataOptions.AffectsRender, OnSamplesChanged));

    public IEnumerable<float>? Samples
    {
        get => (IEnumerable<float>?)GetValue(SamplesProperty);
        set => SetValue(SamplesProperty, value);
    }

    private INotifyCollectionChanged? _samplesNotify;

    private static void OnSamplesChanged(DependencyObject d, DependencyPropertyChangedEventArgs e)
    {
        if (d is not SpectrumChartControl control) return;
        if (control._samplesNotify is not null)
        {
            control._samplesNotify.CollectionChanged -= control.OnSamplesCollectionChanged;
            control._samplesNotify = null;
        }
        control._samplesNotify = e.NewValue as INotifyCollectionChanged;
        if (control._samplesNotify is not null)
        {
            control._samplesNotify.CollectionChanged += control.OnSamplesCollectionChanged;
        }
        control.InvalidateVisual();
    }

    private void OnSamplesCollectionChanged(object? sender, NotifyCollectionChangedEventArgs e) => InvalidateVisual();

    protected override void OnRender(DrawingContext dc)
    {
        base.OnRender(dc);
        dc.DrawRectangle(Brushes.Black, null, new Rect(0, 0, ActualWidth, ActualHeight));
        var values = Samples?.ToArray();
        if (values is null || values.Length < 2 || ActualWidth <= 0 || ActualHeight <= 0)
            return;

        var min = values.Min();
        var max = values.Max();
        var span = max - min;
        if (span < 0.01f) span = 1.0f;

        var guidePen = new Pen(new SolidColorBrush(Color.FromRgb(38, 38, 38)), 1);
        for (var i = 1; i < 4; i++)
        {
            var y = ActualHeight * i / 4.0;
            dc.DrawLine(guidePen, new Point(0, y), new Point(ActualWidth, y));
        }

        var geometry = new StreamGeometry();
        using var ctx = geometry.Open();
        for (var i = 0; i < values.Length; i++)
        {
            var x = i * (ActualWidth / (values.Length - 1.0));
            var normalized = (values[i] - min) / span;
            var y = ActualHeight - (normalized * (ActualHeight - 6.0)) - 3.0;
            var point = new Point(x, y);
            if (i == 0) ctx.BeginFigure(point, false, false);
            else ctx.LineTo(point, true, false);
        }
        geometry.Freeze();
        dc.DrawGeometry(null, new Pen(Brushes.Lime, 1.5), geometry);
    }
}
