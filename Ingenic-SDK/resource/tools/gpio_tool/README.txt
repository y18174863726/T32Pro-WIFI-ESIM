gpiotool 可用来设置或查看gpio状态,使用命令如下:

t33:
  ./gpiotool <A|B|C> <0-31> [ds_mode1|ds_mode2|ds_mode3|ds_mode4] [up|down|no] [func0|func1|func2|func3|input|out0|out1]
t32/t32Pro:
  ./gpiotool <A|B|C> <0-31> [2mA|4mA|8mA|12mA] [up|down|no] [func0-3|input|out0|out1]

参数说明：
  <A|B|C> <0~31>  是两组参数必选，用来指明GPIO组和gpio pin编号。

 后三组配置参数是可选的：
  t32/t32Pro:
  2mA 4mA 8mA 12mA  4档驱动能力配置参数。
  t33:
  ds_mode1 ds_mode2 ds_mode3 ds_mode4  4档驱动能力配置参数。

  up down no        依次是是上拉、下拉、取消上下拉，用来配置上下拉状态。
  func0 func1 func2 func3  用来配置复用功能
  input out0 out1   配置输入输出模式

如果没有配置参数，则直接打印当前gpio状态，有配置参数，且参数正确会打印出配置后的gpio状态。
每组配置参数只能选用一个，配置参数重复或多选以后一个为准，配置参数错误将被忽略。
所有参数大小写均可。

例：
t33:
./gpiotool B 20 ds_mode1 up out1  #设置 GPIO PB20 驱动能力1档 上拉 输出1
t32/t32Pro:
./gpiotool B 20 4mA up out1  #设置 GPIO PB20 驱动能力4mA 上拉 输出1

./gpiotool B 21 out0  #设置 GPIO PB21 输出0
./gpiotool B 25 input  #设置 GPIO PB25 输入模式
