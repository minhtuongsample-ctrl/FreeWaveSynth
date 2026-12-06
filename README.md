# FreeWave Synth (tên tạm - đổi tùy ý)

Synth wavetable miễn phí, mã nguồn gốc, viết bằng JUCE 8 (C++17). Xuất ra VST3 + Standalone.

## Tính năng
- 2 oscillator wavetable (64 khung, nội suy mượt sine -> tri -> saw -> square -> pulse -> formant), mipmap chống aliasing
- Mỗi osc: WT Pos, Level, Octave, Semi, Fine, Unison (1-7), Detune (rải stereo)
- Sub osc (sine/square) và Noise
- Filter SVF: Low/High/Band-pass, Cutoff, Resonance, Drive, Env Amount
- Amp Env và Filter Env (ADSR)
- 2 LFO (sine/tri/saw/square) gán tới: Pitch, Cutoff, WT A, WT B, Amp
- Reverb, Master, 8 giọng, pitch bend, sustain pedal
- Lưu/nạp trạng thái cùng project DAW

## Build
Cần: CMake >= 3.22, trình biên dịch C++17 (Visual Studio 2022 / Xcode / gcc), git, internet (tải JUCE lần đầu).

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

File VST3 nằm trong `build/FreeWaveSynth_artefacts/Release/VST3/`.
Copy vào `C:\Program Files\Common Files\VST3` (Windows) hoặc `~/Library/Audio/Plug-Ins/VST3` (Mac).

## Đổi tên / màu
- Tên: sửa `PLUGIN_NAME` và `COMPANY_NAME` đầu `CMakeLists.txt`
- Màu: sửa `Source/Theme.h`
- Mã plugin (`PLUGIN_CODE`, `PLUGIN_MANUFACTURER_CODE`) nên đổi thành 4 ký tự riêng của bạn.

## Giấy phép
JUCE dùng giấy phép AGPLv3 hoặc thương mại. Nếu phát hành bản VST3 dựng từ JUCE miễn phí, bạn cần công bố mã nguồn
dưới AGPLv3 (đặt repo công khai trên GitHub là đủ). Đọc kỹ trước khi phát hành.

## Gợi ý phát triển tiếp
Mod matrix, preset browser, import wavetable từ file .wav, chế độ mono/legato + glide, delay/chorus, oscilloscope.
