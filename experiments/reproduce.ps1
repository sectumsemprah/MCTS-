param([string]$Reference = "")
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$stage = Join-Path ([IO.Path]::GetTempPath()) ("ice-uct-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stage | Out-Null
foreach ($item in @('CMakeLists.txt', 'src', 'tests', 'data', 'experiments')) {
    Copy-Item -LiteralPath (Join-Path $root $item) -Destination $stage -Recurse
}

function Invoke-Checked {
    $command = $args[0]
    $arguments = $args[1..($args.Length - 1)]
    & $command @arguments
    if ($LASTEXITCODE -ne 0) { throw "$command failed with exit code $LASTEXITCODE" }
}

Invoke-Checked cmake -S $stage -B "$stage/build" -G 'MinGW Makefiles' -DCMAKE_BUILD_TYPE=Release
Invoke-Checked cmake --build "$stage/build" --parallel
Invoke-Checked ctest --test-dir "$stage/build" --output-on-failure
Invoke-Checked python "$stage/experiments/run.py" "$stage/build" "$stage/formal"
Invoke-Checked python "$stage/experiments/plot.py" "$stage/formal" "$stage/figures"
if ($Reference) {
    foreach ($name in @('search.csv', 'matches.csv', 'memory.csv')) {
        $expected = Get-Content -Raw (Join-Path $Reference $name)
        $actual = Get-Content -Raw (Join-Path "$stage/formal" $name)
        if ($expected.Replace("`r`n", "`n") -cne $actual.Replace("`r`n", "`n")) {
            throw "Reference mismatch: $name"
        }
        Write-Output "Reference matched: $name"
    }
}
Write-Output "Reproduction directory: $stage"
