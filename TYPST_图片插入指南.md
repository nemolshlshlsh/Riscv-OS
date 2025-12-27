# Typst 图片插入详细指南

## 1. 基本语法

### 最简单的图片插入
```typst
#image("path/to/image.png")
```

### 带标题的图片（推荐）
```typst
#figure(
  image("path/to/image.png"),
  caption: [图片标题]
)
```

## 2. 图片路径

### 相对路径（推荐）
图片文件相对于 `.typ` 文件的位置：
```typst
// 如果图片在 screenshots/exp1_qemu_output.png
#image("screenshots/exp1_qemu_output.png")

// 如果图片在项目根目录
#image("exp1_output.png")
```

### 绝对路径
```typst
#image("/mnt/d/riscv-os/screenshots/exp1_qemu_output.png")
```

## 3. 图片大小控制

### 按宽度百分比
```typst
#image("screenshots/exp1.png", width: 80%)
#image("screenshots/exp1.png", width: 50%)
```

### 按固定宽度
```typst
#image("screenshots/exp1.png", width: 10cm)
#image("screenshots/exp1.png", width: 400pt)
```

### 按高度
```typst
#image("screenshots/exp1.png", height: 8cm)
```

### 同时指定宽度和高度（会保持比例）
```typst
#image("screenshots/exp1.png", width: 80%, height: 10cm)
```

### 最大宽度/高度
```typst
#image("screenshots/exp1.png", max-width: 80%)
#image("screenshots/exp1.png", max-height: 15cm)
```

## 4. 图片对齐

### 左对齐
```typst
#align(left)[
  #image("screenshots/exp1.png", width: 50%)
]
```

### 居中（默认）
```typst
#align(center)[
  #image("screenshots/exp1.png", width: 80%)
]
```

### 右对齐
```typst
#align(right)[
  #image("screenshots/exp1.png", width: 50%)
]
```

## 5. 完整示例（带标题和说明）

### 示例1：基本带标题的图片
```typst
#figure(
  image("screenshots/exp1_qemu_output.png", width: 80%),
  caption: [实验一 QEMU运行截图 - 显示"Hello OS"输出和启动流程]
)
```

### 示例2：带多行说明的图片
```typst
#figure(
  image("screenshots/exp1_qemu_output.png", width: 80%),
  caption: [
    实验一 QEMU运行截图
    
    截图显示了：
    - 系统启动输出（字符'S'、'P'、'B'、'C'标记）
    - "Hello OS!"输出
    - 基本功能测试的输出结果
  ]
)
```

### 示例3：图片标签和引用
```typst
// 插入图片并添加标签
#figure(
  image("screenshots/exp1_qemu_output.png", width: 80%),
  caption: [实验一 QEMU运行截图],
  label: <exp1-screenshot>
)

// 在文本中引用
如<exp1-screenshot>所示，系统成功启动并输出"Hello OS"。
```

## 6. 图片格式支持

Typst 支持以下图片格式：
- PNG (`.png`) - 推荐，支持透明
- JPEG (`.jpg`, `.jpeg`)
- GIF (`.gif`)
- SVG (`.svg`) - 矢量图
- WebP (`.webp`)

## 7. 实际使用示例

### 在你的实验报告中的用法

#### 当前占位符格式：
```typst
// [图片占位符：实验一 QEMU运行截图 - 显示"Hello OS"输出和启动流程]
// 请在此处插入实验一的QEMU运行截图，截图应清晰显示：
// 1. 系统启动输出（字符'S'、'P'、'B'、'C'标记）
// 2. "Hello OS!"输出（根据test_basic_uart()函数）
// 3. 基本功能测试的输出结果
//
// 使用Typst插入图片的代码（取消注释并替换路径）：
// #figure(
//   image("screenshots/exp1_qemu_output.png", width: 80%),
//   caption: [实验一 QEMU运行截图 - 显示"Hello OS"输出和启动流程]
// )
```

#### 替换为实际代码：
```typst
#figure(
  image("screenshots/exp1_qemu_output.png", width: 80%),
  caption: [实验一 QEMU运行截图 - 显示"Hello OS"输出和启动流程]
)
```

## 8. 常见问题解决

### 问题1：图片找不到
**错误信息**：`error: file not found`

**解决方法**：
1. 检查图片路径是否正确（区分大小写）
2. 确认图片文件确实存在
3. 使用相对路径时，路径相对于 `.typ` 文件位置

```typst
// 错误：路径不存在
#image("screenshots/exp1.png")  // 如果文件不存在

// 正确：确认文件存在
#image("screenshots/exp1_qemu_output.png")  // 文件确实存在
```

### 问题2：图片太大或太小
**解决方法**：调整 `width` 或 `height` 参数

```typst
// 太大，缩小到60%
#image("screenshots/exp1.png", width: 60%)

// 太小，放大到90%
#image("screenshots/exp1.png", width: 90%)
```

### 问题3：图片显示不清晰
**解决方法**：
1. 使用高分辨率截图（建议至少 1920x1080）
2. 保存为 PNG 格式（无损压缩）
3. 确保截图时字体大小合适

## 9. 批量插入多张图片

### 方法1：使用网格布局
```typst
#grid(
  columns: 2,
  gutter: 1cm,
  [
    #figure(
      image("screenshots/exp1_1.png", width: 100%),
      caption: [截图1]
    )
  ],
  [
    #figure(
      image("screenshots/exp1_2.png", width: 100%),
      caption: [截图2]
    )
  ]
)
```

### 方法2：垂直排列
```typst
#figure(
  image("screenshots/exp1_start.png", width: 80%),
  caption: [启动阶段截图]
)

#figure(
  image("screenshots/exp1_output.png", width: 80%),
  caption: [输出结果截图]
)
```

## 10. 图片优化建议

1. **截图尺寸**：建议使用 1920x1080 或更高分辨率
2. **文件格式**：PNG 适合截图（无损），JPEG 适合照片（有损但文件小）
3. **文件大小**：如果图片太大，可以使用工具压缩（如 `pngquant`、`jpegoptim`）
4. **命名规范**：使用有意义的文件名，如 `exp1_qemu_output.png`

## 11. 在你的项目中的具体步骤

### 步骤1：准备截图
1. 运行 QEMU 并截取屏幕
2. 保存到 `screenshots/` 目录
3. 使用有意义的文件名，如 `exp1_qemu_output.png`

### 步骤2：在 Typst 中插入
找到占位符位置，替换为：
```typst
#figure(
  image("screenshots/exp1_qemu_output.png", width: 80%),
  caption: [实验一 QEMU运行截图 - 显示"Hello OS"输出和启动流程]
)
```

### 步骤3：编译验证
```bash
typst compile 实验报告.typ 实验报告.pdf
```

如果图片路径正确，编译会成功；如果路径错误，会显示错误信息。

## 12. 完整示例（实验一）

```typst
=== 第四部分：测试与验证

*运行截图*

以下截图展示了实验一在QEMU中的运行情况：

#figure(
  image("screenshots/exp1_qemu_output.png", width: 80%),
  caption: [
    实验一 QEMU运行截图 - 显示"Hello OS"输出和启动流程
    
    截图清晰显示了：
    1. 系统启动输出（字符'S'、'P'、'B'、'C'标记）
    2. "Hello OS!"输出（根据test_basic_uart()函数）
    3. 基本功能测试的输出结果
  ]
)
```

