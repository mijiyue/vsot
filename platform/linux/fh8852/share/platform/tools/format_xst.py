#!/usr/bin/env python
# -*- coding: utf-8 -*- 
import os
import sys
import  xdrlib
import string
import xlrd
srcFile1 = 'xstr_list_xst.xls'
dstFile1 = '../fs/xstr_list.xst'
srcFile2 = 'x5str_list.xls'
dstFile2 = '../fs/x5str_list.xst'
srcFile3 = 'xstr_errorlist_xst.xls'
dstFile3 = '../fs/xstr_errorlist.xst'
srcFile4 = 'timeZone_list.xls'
dstFile4 = '../fs/html_simp/timeZone_list.xst'
srcFile5 = 'help.xlsx'
dstFile5 = '../fs/html_simp/help.xst'

def open_excel(fname):
    try:
        data = xlrd.open_workbook(fname)
        return data
    except Exception,e:
        print str(e)
        sys.exit(1)

def getCellStr(cell, column):
	if ( cell.ctype == xlrd.book.XL_CELL_NUMBER ):
		if (column == 0):
			cellStr = '%.2f'%cell.value
		else:
			cellStr = '%d'%cell.value
	else:
		cellStr = cell.value
		cellStr = cellStr.encode('utf-8','ignore')
	return cellStr
        
def getCellStr_error(cell):
	if ( cell.ctype == xlrd.book.XL_CELL_NUMBER ):
		cellStr = '%d'%cell.value
	else:
		cellStr = cell.value
		cellStr = cellStr.encode('utf-8','ignore')
	return cellStr

def cvt_excel2xst(fname,fpw,startLine):
    data = open_excel(fname)
    table = data.sheets()[0]
    nrows = table.nrows 
    ncols = table.ncols
    for i in range(startLine,nrows):
    	rowValue = ''
    	for j in range(0,ncols-1):
    		item = getCellStr(table.cell(i,j),j)
    		rowValue += (item.replace('\n',' ').replace('\r','')+'\t')
    	item = getCellStr(table.cell(i,ncols-1),ncols-1)
    	rowValue += (item+'\r\n')
    	fpw.write(rowValue)

def cvt_excel2xst_error(fname,fpw,startLine):
    data = open_excel(fname)
    table = data.sheets()[0]
    nrows = table.nrows 
    ncols = table.ncols
    for i in range(startLine,nrows):
    	rowValue = ''
    	for j in range(0,ncols-1):
    		item = getCellStr_error(table.cell(i,j))
    		rowValue += (item.replace('\n',' ').replace('\r','')+'\t')
    	item = getCellStr_error(table.cell(i,ncols-1))
    	rowValue += (item+'\r\n')
    	fpw.write(rowValue)

def cvt_excel2xst_help(fname,fpw,startLine):
    data = open_excel(fname)
    table = data.sheets()[0]
    nrows = table.nrows 
    ncols = table.ncols
    for i in range(startLine,nrows):
    	rowValue = ''
    	for j in range(0,ncols-1):
    		item = getCellStr(table.cell(i,j),j)
    		rowValue += (item.replace('\r','')+'\t')
    	item = getCellStr(table.cell(i,ncols-1),ncols-1)
    	rowValue += (item+'\r\n')
    	fpw.write(rowValue)
	 
def main():
	startLine = 2
	fdw = file(dstFile1,'w')
	cvt_excel2xst(srcFile1,fdw,startLine)
	fdw.close()
	startLine = 2
	fdw = file(dstFile3,'w')
	cvt_excel2xst_error(srcFile3,fdw,startLine)
	fdw.close()
	startLine = 0
	fdw = file(dstFile2,'w')
	cvt_excel2xst(srcFile2,fdw,startLine)
	fdw.close()
	startLine = 0
	fdw = file(dstFile4,'w')
	cvt_excel2xst(srcFile4,fdw,startLine)
	fdw.close()
	startLine = 0
	fdw = file(dstFile5,'w')
	cvt_excel2xst_help(srcFile5,fdw,startLine)
	fdw.close()
	
if __name__=="__main__":
    main()