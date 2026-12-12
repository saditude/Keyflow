#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
task_cxx="${CXX:-x86_64-w64-mingw32-g++}"
task_windres="${WINDRES:-x86_64-w64-mingw32-windres}"
mkdir -p build dist
"$task_windres" -I src src/app.rc -O coff -o build/app.res
"$task_cxx" -std=c++17 -O2 -s -Wall -Wextra -Wno-missing-field-initializers -Wno-cast-function-type -Wno-misleading-indentation \
  -municode -mwindows -static -static-libgcc -static-libstdc++ \
  src/main.cpp build/app.res -o dist/Keyflow.exe \
  -lgdiplus -lcomctl32 -lcomdlg32 -lshell32 -lole32 -loleaut32 -luuid -loleacc -ldwmapi -lgdi32 -luser32 \
  -Wl,--dynamicbase,--nxcompat,--high-entropy-va
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/core_tests.cpp -o build/core_tests
build/core_tests
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/example_profiles.cpp -o build/example_tests
build/example_tests examples/independent-repeats.kfp examples/two-step-sequence.kfp examples/mouse-clicker.kfp examples/mouse-point-sequence.kfp
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/mouse_motion_tests.cpp -o build/mouse_tests
build/mouse_tests
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/profile_menu_tests.cpp -o build/profile_menu_tests
build/profile_menu_tests
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/input_feedback_tests.cpp -o build/input_feedback_tests
build/input_feedback_tests
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/sequence_macro_tests.cpp -o build/sequence_macro_tests
build/sequence_macro_tests
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/mouse_macro_tests.cpp -o build/mouse_macro_tests
build/mouse_macro_tests
