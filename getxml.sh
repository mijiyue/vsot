#!/bin/bash

# 定义 XML 文件路径
BUILD_MODEL=$1
MANIFEST_FILE=current_manifest.xml
BASE_DIR=`pwd`
XML_DIR=$BASE_DIR/platform/$BUILD_MODEL/share

vsotVersion=""
platformVersion=""
PACKET_DATE=`date   '+%Y-%m-%d-%H.%M.%S'`

repo manifest -r -o $MANIFEST_FILE

# 检查 XML 文件是否存在且不为空
if [ ! -s "$MANIFEST_FILE" ]; then
    echo "Error: $MANIFEST_FILE is empty or does not exist."
    exit 1
fi


# 使用 xmlstarlet 工具来解析和修改 XML 文件
# 如果你没有安装 xmlstarlet，可以通过 apt-get install xmlstarlet 来安装
XMLSTARLET="xmlstarlet"

mapfile -t project_paths < <($XMLSTARLET sel -t -m "//project" -v "concat('',@path)" -n $MANIFEST_FILE)

# 遍历 XML 文件中的每个 <project> 元素
for project_name in "${project_paths[@]}"; do
    # 检查项目目录是否存在
    if [ -d "$project_name" ]; then
        # 切换到项目目录
        cd "$project_name"
        # 检查是否在 Git 仓库中
        if git rev-parse --is-inside-work-tree &>/dev/null; then
            # 获取项目的当前分支
            CURRENT_BRANCH=$(git rev-parse --abbrev-ref HEAD)

            #当前写的比较死，后续优化
            if [ "$project_name" == "." ];then
                vsotVersion=$CURRENT_BRANCH
            elif [ "$project_name" == "platform" ];then
                platformVersion=$CURRENT_BRANCH
            fi

            # 返回上一级目录
            cd $BASE_DIR
            # 更新 XML 文件中的分支名
            $XMLSTARLET ed -L -u "//project[@path='$project_name']/@upstream" -v "$CURRENT_BRANCH" $MANIFEST_FILE
            echo "Updated $project_name to branch: $CURRENT_BRANCH"
        else
            echo "Warning: $project_name is not a Git repository, skipping."
            cd ..
        fi
    else
        echo "Warning: Directory $project_name does not exist, skipping."
    fi
done

XMLNAME=vsot-$vsotVersion-$platformVersion-$PACKET_DATE.xml

rm $XML_DIR/*.xml  &>/dev/null

mv $MANIFEST_FILE $XML_DIR/$XMLNAME