# kawaii
[![Bilibili](https://img.shields.io/badge/Bilibili-00A2D8?style=flat-square&logo=bilibili&logoColor=white)](https://space.bilibili.com/589597433)  
**[English](README.md) | [简中](README.zh-Hans.md)**
## 构建
`kawaii`是一个**纯头文件库**，无任何第三方依赖。  
## 使用
1. 在项目中创建一个`.c`或`.cpp`源文件。
2. **在包含头文件之前**，定义`KAWAII_IMPLEMENTATION`宏。
```c
#define KAWAII_IMPLEMENTATION
#include "kawaii/kawaii.hxx"
```
## 配置宏
要在每个 `#include "kawaii/kawaii.hxx"` 前定义。
| 名称 | 说明 |
| :--- | :--- |
| `KAWAII_XXX` | XXX |
## 许可证
`kawaii`使用[MIT License](LICENSE)。
