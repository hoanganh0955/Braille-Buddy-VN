$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Push-Location $projectRoot
try {
  foreach ($name in @('input_state', 'offline_learning', 'reconnect_policy', 'resource_policy', 'catalog_profile', 'provisioning_policy', 'network_response', 'gpio_revision', 'pause_detector', 'inbox_reader', 'message_sender', 'pin_kdf')) {
    $source = Join-Path $projectRoot "tests\${name}_test.cpp"
    $binary = Join-Path $projectRoot "tests\${name}_test.exe"
    & g++ -std=c++17 -Wall -Wextra -Werror $source -o $binary
    if ($LASTEXITCODE -ne 0) { throw "C++ compile failed: $name" }
    & $binary
    if ($LASTEXITCODE -ne 0) { throw "C++ test failed: $name" }
    Write-Output "PASS C++ $name"
  }
  $catalogSource = Join-Path $projectRoot 'tests\catalog_profile_test.cpp'
  $catalogBinary = Join-Path $projectRoot 'tests\catalog_profile_source_dev_test.exe'
  & g++ -std=c++17 -Wall -Wextra -Werror -DBB_ALLOW_SOURCE_VERIFIED_CONTENT=1 $catalogSource -o $catalogBinary
  if ($LASTEXITCODE -ne 0) { throw 'C++ source-verified catalog compile failed' }
  & $catalogBinary
  if ($LASTEXITCODE -ne 0) { throw 'C++ source-verified catalog test failed' }
  Write-Output 'PASS C++ catalog_profile_source_dev'
  $messageSource = Join-Path $projectRoot 'tests\message_composer_test.cpp'
  $messageBinary = Join-Path $projectRoot 'tests\message_composer_test.exe'
  & g++ -std=c++17 -Wall -Wextra -Werror -DBB_ALLOW_SOURCE_VERIFIED_CONTENT=1 $messageSource -o $messageBinary
  if ($LASTEXITCODE -ne 0) { throw 'C++ message composer compile failed' }
  & $messageBinary
  if ($LASTEXITCODE -ne 0) { throw 'C++ message composer test failed' }
  Write-Output 'PASS C++ message_composer'
  $pinSource = Join-Path $projectRoot 'tests\pin_management_test.cpp'
  $pinBinary = Join-Path $projectRoot 'tests\pin_management_test.exe'
  & g++ -std=c++17 -Wall -Wextra -Werror -I (Join-Path $projectRoot 'tests\stubs') $pinSource -o $pinBinary
  if ($LASTEXITCODE -ne 0) { throw 'C++ PIN management compile failed' }
  & $pinBinary
  if ($LASTEXITCODE -ne 0) { throw 'C++ PIN management test failed' }
  Write-Output 'PASS C++ pin_management'
  $env:UV_CACHE_DIR = Join-Path $projectRoot '.uv-cache'
  & uv run --no-project --offline python -m unittest discover -s tests -p 'test_*.py' -v
  if ($LASTEXITCODE -ne 0) { throw 'Python unittest failed' }
  & uv run --no-project --offline python tools/validate_lessons.py
  if ($LASTEXITCODE -ne 0) { throw 'Lesson inventory validation failed' }
  & uv run --no-project --offline python tools/validate_audio.py --inventory-only
  if ($LASTEXITCODE -ne 0) { throw 'Audio inventory validation failed' }
} finally {
  Pop-Location
}
