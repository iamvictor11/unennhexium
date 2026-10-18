# Luv Lang
[![Bilibili](https://img.shields.io/badge/Bilibili-00A2D8?style=flat-square&logo=bilibili&logoColor=white)](https://space.bilibili.com/589597433)  
**[English](README.md) | [简中](README.zh-Hans.md)**
## Build
`kawaii` is a **header-only library** with no third-party dependencies.  
## Usage
1. Create a `.c` or `.cpp` source file in your project.
2. **Before including the header**, define the `KAWAII_IMPLEMENTATION` macro.
```c
#define KAWAII_IMPLEMENTATION
#include "kawaii/kawaii.hxx"
```
## Configuration Macros
Must be defined before each `#include "kawaii/kawaii.hxx"`.
| Name | Description |
| :--- | :--- |
| `KAWAII_XXX` | XXX |
## License
`kawaii` is licensed under the [MIT License](LICENSE).
