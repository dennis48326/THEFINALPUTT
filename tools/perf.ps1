# Measures the heaviest course: first tee and one shot at Sawgrass, par 5s only (hole 2 first), 60 fps, with GPU times. usage: perf.ps1 <run> "<settings, without the -->" [places above Valhalla]
param([string]$run, [string]$settings, [string]$d = '1')
& "$PSScriptRoot\tour.ps1" $run "tw14.frame_rate=60 perf.gpu_timing=true $settings" "saw:${d}:4"
python "$PSScriptRoot\gputime.py" "$PSScriptRoot\..\tw14\logs\${run}_saw.csv"
