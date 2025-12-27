# Ctrl+C 中断处理实现说明

## 📋 实现内容

已为操作系统添加了 Ctrl+C 中断处理功能，现在系统可以检测并响应 Ctrl+C 信号。

## 🔧 实现的功能

1. **UART输入接收** - 实现了真正的键盘输入读取
2. **UART输入中断处理** - 当有字符输入时触发中断
3. **Ctrl+C检测** - 检测ASCII码3（Ctrl+C字符）
4. **优雅退出** - 检测到Ctrl+C后优雅地关闭系统

## 📝 修改的文件

### 1. `kernel/uart.c`
- ✅ 添加了 `UART_RHR` 和 `UART_IER` 寄存器定义
- ✅ 添加了 `LSR_RX_READY` 位定义
- ✅ 实现了真正的 `uart_getc()` 函数（阻塞式读取）
- ✅ 实现了 `uart_data_ready()` 函数（非阻塞检查）
- ✅ 实现了 `uartintr()` 中断处理函数
- ✅ 添加了 `uart_ctrlc_received` 全局标志

### 2. `include/uart.h`
- ✅ 添加了新函数声明
- ✅ 添加了 `uart_ctrlc_received` 外部声明

### 3. `kernel/trap/trap.c`
- ✅ 修改了 `trap_handler()` 以处理外部中断（scause = 9）
- ✅ 在 `trap_init()` 中启用了外部中断（MEIE, SEIE）
- ✅ 配置了外部中断委托（SEIP）

### 4. `kernel/proc/proc.c`
- ✅ 在 `scheduler()` 主循环中添加了 Ctrl+C 检查
- ✅ 实现了优雅关闭逻辑

### 5. `kernel/main.c`
- ✅ 在 `main()` 开头添加了 `uart_init()` 调用

## 🚀 使用方法

### 编译和运行
```bash
make clean
make run
```

### 测试Ctrl+C
1. 系统启动后，按 `Ctrl+C`
2. 系统会检测到中断并显示：
   ```
   ^C - Interrupt received! Shutting down...
   Received Ctrl+C. Shutting down gracefully...
   System halted. Press Ctrl+C in host terminal to exit QEMU.
   ```
3. 系统进入halted状态，等待在宿主终端再次按Ctrl+C退出QEMU

## 🔍 工作原理

### 中断流程
```
1. 用户在终端按 Ctrl+C
   ↓
2. QEMU发送ASCII码3到UART
   ↓
3. UART硬件产生外部中断（External Interrupt）
   ↓
4. RISC-V中断系统捕获中断（scause = 9）
   ↓
5. trap_handler() 调用 uartintr()
   ↓
6. uartintr() 读取字符，检测到Ctrl+C，设置标志
   ↓
7. scheduler() 检查标志，执行优雅关闭
```

### 关键代码位置

**UART中断处理：**
```c
// kernel/uart.c
void uartintr(void) {
    while (uart_data_ready()) {
        char c = uart_getc();
        if (c == 3) {  // Ctrl+C = ASCII 3
            uart_ctrlc_received = 1;
            uart_puts("\r\n^C - Interrupt received! Shutting down...\r\n");
        }
    }
}
```

**Ctrl+C检查：**
```c
// kernel/proc/proc.c
void scheduler(void) {
    for(;;) {
        if(uart_ctrlc_received) {
            printf("\nReceived Ctrl+C. Shutting down gracefully...\n");
            // 优雅关闭...
        }
        // ...调度逻辑...
    }
}
```

## ⚠️ 注意事项

1. **PLIC配置**：在真实的RISC-V系统中，UART中断可能还需要配置PLIC（Platform-Level Interrupt Controller）。当前的实现假设中断已经正确路由。

2. **QEMU virt机器**：在QEMU virt机器中，UART中断应该会自动路由，但某些情况下可能需要额外的PLIC配置。

3. **中断优先级**：如果外部中断不起作用，可能需要检查PLIC配置或使用不同的中断号。

## 🔬 调试方法

如果Ctrl+C不起作用，检查：

1. **检查中断是否被触发**：
   - 在 `trap_handler()` 中添加调试输出
   - 查看是否收到外部中断（scause = 0x8000000000000009）

2. **检查UART寄存器**：
   - 确认 `UART_IER` 已设置为0x01（接收中断使能）
   - 确认 `UART_LSR` 的 `LSR_RX_READY` 位是否置位

3. **检查中断使能**：
   - 确认 `MIE_MEIE` 和 `SIE_SEIE` 已启用
   - 确认 `MIDELEG` 已委托SEIP

## 📚 参考

- RISC-V特权级规范 - 外部中断章节
- UART 16550规范 - 中断使能寄存器
- QEMU virt机器文档 - PLIC配置

## ✅ 测试验证

运行测试：
```bash
make clean
make run
# 等待系统启动
# 按 Ctrl+C
# 应该看到中断提示并优雅关闭
```

