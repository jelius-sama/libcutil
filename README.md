## Compile and run

### 1. Debug build shared object, headers, and test
```shell
cmake -B build -DBUILD_TESTING=ON -DBUILD_SHARED_LIBS=ON -DCMAKE_BUILD_TYPE=Debug -G Ninja
cmake --build build
./build/cutil_test
```

### 2. Release build shared object, headers, and test
```shell
cmake -B build -DBUILD_TESTING=ON -DBUILD_SHARED_LIBS=ON -DCMAKE_BUILD_TYPE=Release -G Ninja
cmake --build build
./build/cutil_test
```

### 3. Release build shared object, headers, and test with Debug Info
```shell
cmake -B build -DBUILD_TESTING=ON -DBUILD_SHARED_LIBS=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo -G Ninja
cmake --build build
./build/cutil_test
```

### 4. Debug build only shared object and headers
```shell
cmake -B build -DBUILD_SHARED_LIBS=ON -DCMAKE_BUILD_TYPE=Debug -G Ninja
cmake --build build
./build/cutil_test
```

### 5. Release build only shared object and headers
```shell
cmake -B build -DBUILD_SHARED_LIBS=ON -DCMAKE_BUILD_TYPE=Release -G Ninja
cmake --build build
./build/cutil_test
```

### 6. Release build only shared object with Debug Info and headers
```shell
cmake -B build -DBUILD_SHARED_LIBS=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo -G Ninja
cmake --build build
./build/cutil_test
```

> [!INFO]
> To cross compile from aarch64 to amd64 or vice versa use the flag `-DCMAKE_TOOLCHAIN_FILE=amd64-toolchain.cmake` or `-DCMAKE_TOOLCHAIN_FILE=aarch64-toolchain.cmake`.
> Make sure to prepare the sysroot before running this.
