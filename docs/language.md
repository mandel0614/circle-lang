# Circle 语言草案

本草案描述参考解释器已实现的子集。一个 `.ce` 文件定义一组具名输入，以及在一次观测上计算的一个或多个输出。输入由调用方提供。

```text
input left
input right
output right_signal = right
output turn = right - left
```

## 语法

每条声明占一行。空行和从 `#` 到行末的注释会被忽略。词之间可以使用空格或制表符，`=` 和 `-` 两侧的空格可省略。

```ebnf
program     = { input_decl }, output_decl, { output_decl } ;
input_decl  = "input", name ;
output_decl = "output", name, "=", name, [ "-", name ] ;
```

名称区分大小写，以 ASCII 字母或下划线开头，后续可使用字母、数字或下划线。`input` 和 `output` 为保留字。所有声明共用同一名称空间，名称须唯一。输出表达式中的每个操作数必须引用已经声明的输入。

## 执行语义

`circle check FILE` 校验整个文件。校验成功时静默退出。语法或名称有误时，解释器在标准错误流中报告文件和行号，并以非零状态退出。

`circle run FILE NAME=VALUE ...` 对每个输入绑定一次，参数顺序可任意。一个值可以是带正负号和十进制指数的有限浮点数。表达式可以直接传递一个输入，或计算两个输入的差。每次运行处理一个样本，所有表达式读取同一组输入。

运行成功后，解释器按声明顺序输出各行 `名称=数值`。如果绑定错误或计算溢出，整次运行失败，标准输出没有部分结果。
