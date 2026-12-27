py -3.11 -m venv "%USERPROFILE%\XXXX\venv"
"%USERPROFILE%\XXXX\venv\Scripts\python" -m pip install torch==2.5.1 demucs==4.1.0 soundfile librosa pretty_midi "setuptools<81"
copy /Y "%~dp0xxxx.py" "%USERPROFILE%\XXXX\"
pause
