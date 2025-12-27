# Directory Inode（目录inode）详解

## 一、什么是 Inode？

**Inode（Index Node）** 是文件系统中用于存储文件或目录元数据的数据结构。每个文件或目录都有一个唯一的inode号（inum），inode包含：
- 文件类型（文件、目录、设备）
- 文件大小
- 数据块地址
- 链接数
- 权限信息等

## 二、Directory Inode（目录inode）vs File Inode（文件inode）

### 1. 相同点

两者都使用相同的 `struct dinode` 结构：

```c
struct dinode {
  short type;           // 文件类型（T_DIR=1 或 T_FILE=2）
  short major;          // 主设备号
  short minor;          // 次设备号
  short nlink;          // 链接数
  uint size;            // 大小（字节）
  uint addrs[NDIRECT+1]; // 数据块地址数组
};
```

### 2. 不同点

| 特性 | File Inode | Directory Inode |
|------|-----------|----------------|
| **type字段** | `T_FILE = 2` | `T_DIR = 1` |
| **数据内容** | 文件的实际数据（文本、二进制等） | 目录项列表（dirent结构） |
| **数据格式** | 任意字节序列 | 结构化的目录项数组 |
| **用途** | 存储用户数据 | 组织文件系统层次结构 |

## 三、Directory Inode 的数据内容

### 1. 目录项结构（dirent）

目录inode的数据块中存储的是目录项（directory entry）数组：

```c
struct dirent {
  ushort inum;        // 指向的inode号
  char name[DIRSIZ];  // 文件名（最多14字节）
};
```

### 2. 目录内容示例

假设有一个目录包含以下文件：
- `file1.txt` -> inode 5
- `file2.txt` -> inode 7
- `subdir` -> inode 10

那么目录inode的数据块内容可能是：

```
偏移量  内容
0-15    [inum=5, name="file1.txt    "]
16-31   [inum=7, name="file2.txt    "]
32-47   [inum=10, name="subdir      "]
48-63   [inum=0, name="            "]  // 空闲目录项
...
```

### 3. 目录大小

- `size` 字段表示目录的大小（字节数）
- 目录大小 = 目录项数量 × sizeof(struct dirent)
- 每个目录项固定16字节（2字节inum + 14字节name）

## 四、Directory Inode 的操作

### 1. 创建目录

```c
// 分配目录inode
struct inode *dp = ialloc(ROOTDEV, T_DIR);
ilock(dp);
// dp->type = T_DIR
// dp->size = 0（初始为空）
```

### 2. 在目录中添加条目（dirlink）

```c
// 在目录dp中创建链接，将文件名name链接到inode号inum
dirlink(dp, "file1.txt", 5);
```

**内部操作：**
1. 在目录的数据块中查找空闲目录项位置
2. 创建新的目录项：`{inum=5, name="file1.txt"}`
3. 使用 `writei()` 写入目录数据块
4. 更新目录的 `size` 字段

### 3. 查找目录中的条目（dirlookup）

```c
// 在目录dp中查找文件名name
struct inode *ip = dirlookup(dp, "file1.txt", &off);
```

**内部操作：**
1. 遍历目录的所有目录项（通过 `readi()` 读取）
2. 比较每个目录项的 `name` 字段
3. 找到匹配的目录项，返回对应的inode（通过 `iget()`）

### 4. 目录遍历

```c
// 遍历目录中的所有条目
for(uint off = 0; off < dp->size; off += sizeof(struct dirent)) {
    struct dirent de;
    readi(dp, 0, (uint64)&de, off, sizeof(de));
    if(de.inum == 0) continue;  // 跳过空闲目录项
    // 处理目录项 de.name -> de.inum
}
```

## 五、目录inode的存储结构

### 1. 磁盘布局

```
磁盘块布局：
[ boot | super | log | inode blocks | bitmap | data blocks ]
                                    ↑
                            目录inode在这里
                                    ↓
                           数据块存储目录项
```

### 2. 目录inode示例

假设目录inode号为3：

```
Inode 3 (目录):
  type = T_DIR (1)
  size = 48 (3个目录项 × 16字节)
  addrs[0] = 100  // 第一个数据块
  addrs[1] = 0    // 未使用
  ...

数据块100的内容：
  偏移0-15:   {inum=5, name="file1.txt    "}
  偏移16-31:  {inum=7, name="file2.txt    "}
  偏移32-47:  {inum=10, name="subdir      "}
  偏移48+:    空闲
```

## 六、目录inode的特殊性

### 1. 根目录

- 根目录的inode号固定为 `ROOTINO = 1`
- 系统启动时自动创建
- 所有绝对路径都从根目录开始

### 2. 目录的链接数（nlink）

- `nlink` 表示有多少个目录项指向这个inode
- 目录的 `nlink` 至少为2：
  - 1个来自父目录的目录项
  - 1个来自自身的 "." 目录项
- 如果有子目录，每个子目录的 ".." 也会增加父目录的 `nlink`

### 3. 目录不能直接写入

- 目录的内容（目录项）只能通过 `dirlink()` 和 `dirlookup()` 操作
- 不能像普通文件那样直接使用 `writei()` 写入任意数据
- 必须遵循 `dirent` 结构格式

## 七、实际使用示例

### 创建目录和文件

```c
// 1. 创建目录inode
begin_op();
struct inode *dir = ialloc(ROOTDEV, T_DIR);
ilock(dir);
end_op();

// 2. 创建文件inode
begin_op();
struct inode *file = ialloc(ROOTDEV, T_FILE);
ilock(file);
end_op();

// 3. 在目录中创建链接
begin_op();
dirlink(dir, "myfile.txt", file->inum);
end_op();
```

### 查找文件

```c
// 1. 打开目录
struct inode *dir = iget(ROOTDEV, ROOTINO);
ilock(dir);

// 2. 查找文件
struct inode *file = dirlookup(dir, "myfile.txt", &off);

// 3. 使用文件
// ...

// 4. 释放
iunlockput(dir);
iunlockput(file);
```

## 八、总结

**Directory Inode（目录inode）** 是：
1. **类型为 T_DIR 的inode**：标识这是一个目录
2. **存储目录项列表**：数据块中存储的是 `dirent` 结构数组
3. **文件系统的组织者**：通过目录项将文件名映射到inode号
4. **层次结构的基础**：支持文件系统的树形目录结构

**关键理解：**
- 目录inode和文件inode使用相同的结构
- 区别在于 `type` 字段和数据内容的格式
- 目录inode的数据是结构化的目录项，文件inode的数据是任意的用户数据
- 目录操作（dirlink、dirlookup）专门处理目录inode的特殊数据格式

