param(
    [Parameter(Position = 0)]
    [string]$ModelDir,
    [switch]$Build
)

$ErrorActionPreference = "Stop"
$RepoRoot = $PSScriptRoot
$ModelsRoot = Join-Path $RepoRoot "models"
$SrcRoot = Join-Path $RepoRoot "src"

if ([string]::IsNullOrWhiteSpace($ModelDir)) {
    $Latest = Get-ChildItem -Path $ModelsRoot -Directory | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $Latest) {
        Write-Error "No model directories found under $ModelsRoot"
    }
    $TargetDir = $Latest.FullName
    Write-Host "[deploy_model] Auto-selected latest model: $($Latest.Name)" -ForegroundColor Cyan
} else {
    if (Test-Path $ModelDir) {
        $TargetDir = (Resolve-Path $ModelDir).Path
    } else {
        $Candidate = Join-Path $ModelsRoot $ModelDir
        if (-not (Test-Path $Candidate)) {
            Write-Error "Model directory not found: $ModelDir (checked $Candidate)"
        }
        $TargetDir = (Resolve-Path $Candidate).Path
    }
}

$WeightsSrc = Join-Path $TargetDir "venom_model_weights.h"
$VectorsSrc = Join-Path $TargetDir "venom_model_test_vectors.h"

if (-not (Test-Path $WeightsSrc)) {
    Write-Error "Missing venom_model_weights.h in $TargetDir"
}
if (-not (Test-Path $VectorsSrc)) {
    Write-Error "Missing venom_model_test_vectors.h in $TargetDir"
}

Copy-Item -Path $WeightsSrc -Destination (Join-Path $SrcRoot "venom_model_weights.h") -Force
Copy-Item -Path $VectorsSrc -Destination (Join-Path $SrcRoot "venom_model_test_vectors.h") -Force

Write-Host "[deploy_model] Copied venom_model_weights.h & venom_model_test_vectors.h -> src/" -ForegroundColor Green

$SummaryPath = Join-Path $TargetDir "training_summary.json"
if (Test-Path $SummaryPath) {
    $Summary = Get-Content $SummaryPath -Raw | ConvertFrom-Json
    if ($Summary.c_headers) {
        Write-Host ("[deploy_model] Spec: input_dim={0}, hidden_dim={1}, layers={2}, test_vectors={3}" -f `
            $Summary.c_headers.input_dim, $Summary.c_headers.hidden_dim, `
            $Summary.c_headers.num_layers, $Summary.c_headers.num_test_vectors) -ForegroundColor Yellow
    }
}

if ($Build) {
    Write-Host "[deploy_model] Running PlatformIO build..." -ForegroundColor Cyan
    Push-Location $RepoRoot
    try {
        pio run -e m5stack-sticks3
        if ($LASTEXITCODE -ne 0) {
            exit $LASTEXITCODE
        }
    } finally {
        Pop-Location
    }
}
