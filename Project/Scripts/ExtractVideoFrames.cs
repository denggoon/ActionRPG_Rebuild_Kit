using System;
using System.Globalization;
using System.IO;
using System.Threading.Tasks;
using Windows.Media.Editing;
using Windows.Storage;
using Windows.Storage.Streams;

internal static class ExtractVideoFrames
{
    private static async Task<int> Main(string[] args)
    {
        if (args.Length != 3)
        {
            Console.Error.WriteLine("사용법: ExtractVideoFrames <영상> <출력 폴더> <간격 초>");
            return 1;
        }

        string constVideoPath = Path.GetFullPath(args[0]);
        string constOutputDirectory = Path.GetFullPath(args[1]);
        double constIntervalSeconds = double.Parse(args[2], CultureInfo.InvariantCulture);
        Directory.CreateDirectory(constOutputDirectory);

        StorageFile constFile = await StorageFile.GetFileFromPathAsync(constVideoPath);
        MediaClip constClip = await MediaClip.CreateFromFileAsync(constFile);
        MediaComposition constComposition = new MediaComposition();
        constComposition.Clips.Add(constClip);

        double constDurationSeconds = constComposition.Duration.TotalSeconds;
        int index = 0;
        for (double seconds = 0.0; seconds <= constDurationSeconds; seconds += constIntervalSeconds)
        {
            using (IRandomAccessStreamWithContentType stream = await constComposition.GetThumbnailAsync(
                TimeSpan.FromSeconds(seconds), 0, 0, VideoFramePrecision.NearestFrame))
            using (Stream input = stream.AsStreamForRead())
            using (FileStream output = File.Create(Path.Combine(
                constOutputDirectory,
                string.Format(CultureInfo.InvariantCulture, "frame-{0:D3}-{1:F2}s.jpg", index, seconds))))
            {
                await input.CopyToAsync(output);
            }
            index++;
        }

        Console.WriteLine($"{constDurationSeconds:F3}초, {index}프레임 → {constOutputDirectory}");
        return 0;
    }
}
