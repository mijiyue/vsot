/******************************************
描述如何将xls文件转换成xst文件
******************************************/
环境:
1，转换需要python，检查linux系统是否带有python，如果没有python自己安装
2，安装xlrd，python脚本中需要xlrd的一些命令
转换命令：python format_xst.py 
生成xstr_list.xst文件的目录在romfs\linux\fs下

步骤:
1.当前目录创建fs、tools目录
 $ mkdir fs && mkdir tools
 
2.将需要修改的1.mmiset移到fs目录并解压
 $ cd fs
 $ tar -zxvf 1.mmiset
 
3.将修改完的原excel翻译文件(.xls)及python脚本移到tools目录并执行python脚本更新fs下的翻译(xst)
 $ cd ../tools && python format_xst.py
 
4.返回fs目录，重新打包1.mmiset
 $ cd ../fs && tar -zcvf 1.mmiset *
 
备注：若只需修改单个翻译文件，可以修改python脚本只转一个xls文件为xst文件，替换原来的xst文件，重新打包
方法：
      打开python脚本format_xst.py
      '#'注释掉main()中不需要转的文件
	  可以修改转换后的xst文件路径为当前路径（去掉dstFilen的'../fs/'）