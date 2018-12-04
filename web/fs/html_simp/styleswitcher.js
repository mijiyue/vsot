// JavaScript Document
if(window.screen)
var winwidth = screen.width;
if(winwidth > 1024)
document.write("<link rel=\"stylesheet\" type = \"text\/css\" id = \"css\" href = \"style.css\">");
if(winwidth >800 && winwidth <= 1024)
document.write("<link rel=\"stylesheet\" type = \"text\/css\" id = \"css\" href = \"1024.css\">");
else if(winwidth <= 800)
document.write("<link rel=\"stylesheet\" type = \"text\/css\" id = \"css\" href = \"800.css\">");
document.write("<script language='javascript' type='text/javascript' src='/lang.js'></script>");
function lWrite(key){
	document.write(key);
}
