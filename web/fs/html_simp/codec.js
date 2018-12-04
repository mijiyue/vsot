// codec
function getArray(str,label) {
	return str.split(label);
}

function getShowArray(array) {
	var tmp=new Array();
	array=array.slice(0);
	for (var i in array){
		tmp[i] = getCodecValue(array[i]);
	}
	return tmp;
}

function getCodecValue(key) {
	var value;
	switch(key){
		case 'PCMA':
			value="G.711A";
			break;
		case 'PCMU':
			value="G.711U";
			break;
		case 'G726-16':
			value="G.726-16";
			break;
		case 'G726-24':
			value="G.726-24";
			break;
		case 'G726-32':
			value="G.726-32";
			break;
		case 'G726-40':
			value="G.726-40";
			break;
		case 'G729':
			value="G.729AB";
			break;
		case 'G723':
			value="G.723.1";
			break;
		case 'iLBC':
			value="iLBC";
			break;
		case 'AMR':
			value="AMR";
			break;
		case 'telephone-event':
			value="telephone-event";
			break;
		case 'G722':
			value="G.722";
			break;
		case 'AMR-WB':
			value="AMR-WB";
			break;
		case 'opus':
			value="opus";
			break;
		default:
			value=key;
			break;
	}
	return value;
}

function move_list_item(src,dst,keepListID,enSelectID,resetListID,disSelectID) {
	for(index=0;index<src.length;index++){
		if(src.options[index].selected==false)
			continue;
		var text=src.options[index].text;
		var value=src.options[index].value;
		var varItem = new Option(text,value);
		dst.options.add(varItem);
		src.remove(index--);
	}
	changeTextValue(keepListID,enSelectID,resetListID,disSelectID);
}

function raise_list_item(list, offset) {	
	var arrKeyIndexs = getSelectedIndexs(list, (offset > 0 ? true : false));
	for(var i=0; i<arrKeyIndexs.length; i++)
	{
		var iIndex = arrKeyIndexs[i];
		var iTargerIndex = iIndex + offset;
		if(0 <= iTargerIndex && iTargerIndex < list.length)
		{
			switch_list_item(list, iIndex, iTargerIndex);
			list.options[iIndex].selected = false;
			list.options[iTargerIndex].selected = true;
		}
	}
}

function switch_list_item(list, iSrc, iDst) {
	var srcItemText = list.options[iSrc].text;	
	var srcItemValue = list.options[iSrc].value;
	var dstItemText = list.options[iDst].text;
	var dstItemValue = list.options[iDst].value;
	list.options[iSrc] = new Option(dstItemText, dstItemValue); 
	list.options[iDst] = new Option(srcItemText, srcItemValue); 
}

function getSelectedIndexs(objList, bReverse) {
	var arrResult = [];
	for(var iIndex=0; iIndex<objList.length; iIndex++) {
		if(objList.options[iIndex].selected == true) arrResult.push(iIndex);
	}
	return (bReverse && bReverse == true) ? arrResult.reverse() : arrResult;
}

function initCodec(dislist,enlist,allcodec,encodec) {
	var codec_all=getArray(allcodec,",").slice(0);
	var show_codec_all=getShowArray(codec_all).slice(0);
	var codec_en=getArray(encodec,",").slice(0);	
	var show_codec_en=getShowArray(codec_en).slice(0);
		if(codec_en !=""){
		for (var i in codec_all){
			for(var j in codec_en){
				if (codec_all[i]==codec_en[j]){ 		
					show_codec_en[j] = show_codec_all[i] != undefined?show_codec_all[i]:codec_en[j];
					break;
				}
				if(codec_en.length-1==j){
					var varItem = new Option(show_codec_all[i] != undefined?show_codec_all[i]:codec_all[i],codec_all[i]); 
					dislist.options.add(varItem); 
				}
			}
		}
		for(var j in codec_en){
			var varItem = new Option(show_codec_en[j], codec_en[j]); 
			enlist.options.add(varItem);
		}
	}else{
		for(var j in codec_all){
			var varItem = new Option(show_codec_all[j] != undefined?show_codec_all[j]:codec_all[j],codec_all[j]); 
			dislist.options.add(varItem);
		}
	}	
}

function saveCodec(srcObj,distObj) {
	var select_enable_list;
	var tmp=new Array();
	var len=srcObj.length;
	for(var index=0; index<len; index++){
		tmp[index]=srcObj.options[index].value;
	}
	select_enable_list=tmp.join(",");
	distObj.value=select_enable_list;
}

function changeTextValue(keepListID,enSelectID,resetListID,disSelectID){
	var keepList = document.getElementById(keepListID);
	var enSelect = document.getElementById(enSelectID);
	
	var resetList = document.getElementById(resetListID);
	var disSelect = document.getElementById(disSelectID);	
	
	keepList.innerHTML = "";
	resetList.innerHTML = "";
	
	for(i=0; i<enSelect.length; i++){
		if(i == enSelect.length - 1){
			keepList.innerHTML += enSelect.options[i].innerHTML;
		}else{
			keepList.innerHTML += enSelect.options[i].innerHTML + ",";	
		}
	}
	
	for(i=0; i<disSelect.length; i++){
		if(i == disSelect.length - 1){
			resetList.innerHTML += disSelect.options[i].innerHTML;
		}else{
			resetList.innerHTML += disSelect.options[i].innerHTML + ",";	
		}
	}
}