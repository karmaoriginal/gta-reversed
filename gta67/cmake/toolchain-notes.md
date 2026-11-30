# Notas de toolchain Android (GTA67)

No se usa un `toolchain file` propio: Gradle `externalNativeBuild` + el toolchain
del NDK (`$NDK/build/cmake/android.toolchain.cmake`) es la vía soportada, ya
cableada en `android/app/build.gradle.kts` (`abiFilters arm64-v8a`,
`ANDROID_STL=c++_shared`, C++20).

Para builds manuales por CLI (CI avanzada / Conan), invocar CMake con:

```sh
cmake -S gta67/android/app/src/main/cpp -B build-android \
  -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-29 \
  -DANDROID_STL=c++_shared
```

Requisitos a verificar en máquina real (pendiente, sin NDK en sandbox):
C++20 del Clang NDK, `page-size 16KB` (AGP/NDK recientes OK por defecto),
`c++_shared` empaquetado en el APK.
