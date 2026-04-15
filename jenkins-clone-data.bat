@echo off

echo "*** Running jenkins-clone-data.bat..."

REM ===========================================================================
REM Configure environment on Jenkins machine
REM ===========================================================================

call "%~dp0"jenkins-custom.bat

REM ===========================================================================
REM Clone repo with data
REM
REM Notes:
REM   - shallow + single-branch: history is not needed by tests, and full
REM     clones are prone to TCP resets on this link.
REM   - retry loop: one reset should not fail the whole build.
REM   - errors propagate: previously an empty data dir silently ran all tests
REM     to failure; now the build aborts fast if data is unavailable.
REM ===========================================================================

if exist confidential-data rmdir /s /q confidential-data
if exist data\private rmdir /s /q data\private
mkdir data\private

set ATTEMPTS=0
:clone_retry
set /a ATTEMPTS+=1
echo "*** Clone attempt %ATTEMPTS%..."
git clone --depth=1 --single-branch https://gitlab.com/ssv/analysissitus_data.git ./confidential-data
if %ERRORLEVEL% EQU 0 goto clone_ok
if %ATTEMPTS% LSS 3 (
    echo "*** Clone attempt %ATTEMPTS% failed, cleaning up and retrying..."
    if exist confidential-data rmdir /s /q confidential-data
    ping -n 11 127.0.0.1 >nul
    goto clone_retry
)
echo "*** ERROR: failed to clone data repo after %ATTEMPTS% attempts"
exit /b 1

:clone_ok
xcopy /s /e /i /q confidential-data\data data\private
if %ERRORLEVEL% NEQ 0 (
    echo "*** ERROR: xcopy failed to copy data into data\private"
    exit /b 1
)
