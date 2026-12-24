# Speaks Vietnamese text with the voice installed in Windows. Works offline.
# -List shows the installed Vietnamese voices. Output is the voice's own WAV format.
param([switch]$List, [string]$TextFile, [string]$Out, [double]$Rate = 1.0, [string]$Language = 'vi-VN')
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Runtime.WindowsRuntime
[void][Windows.Media.SpeechSynthesis.SpeechSynthesizer, Windows.Media.SpeechSynthesis, ContentType = WindowsRuntime]
[void][Windows.Storage.Streams.DataReader, Windows.Storage.Streams, ContentType = WindowsRuntime]
$asTask = [WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
  $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and
  $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' } | Select-Object -First 1
function Wait-Operation($operation, [type]$type) {
  $task = $asTask.MakeGenericMethod($type).Invoke($null, @($operation)); $task.Wait(); $task.Result
}
$voices = @([Windows.Media.SpeechSynthesis.SpeechSynthesizer]::AllVoices | Where-Object { $_.Language -eq $Language })
if ($List) { "VI_VOICES=$($voices.Count)"; $voices | ForEach-Object { "$($_.DisplayName) | $($_.Gender)" }; exit 0 }
if (-not $voices) { throw 'NO_VIETNAMESE_VOICE' }
$synth = New-Object Windows.Media.SpeechSynthesis.SpeechSynthesizer
$synth.Voice = $voices[0]; $synth.Options.SpeakingRate = $Rate
$text = [IO.File]::ReadAllText($TextFile, [Text.Encoding]::UTF8)
$stream = Wait-Operation ($synth.SynthesizeTextToStreamAsync($text)) ([Windows.Media.SpeechSynthesis.SpeechSynthesisStream])
$reader = New-Object Windows.Storage.Streams.DataReader ($stream.GetInputStreamAt(0))
[void](Wait-Operation ($reader.LoadAsync([uint32]$stream.Size)) ([uint32]))
$bytes = New-Object byte[] ([int]$stream.Size); $reader.ReadBytes($bytes)
[IO.File]::WriteAllBytes($Out, $bytes); "WROTE $($bytes.Length)"
