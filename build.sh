#!/bin/bash

# set -x
USAGE="Useage:\n\t ./"$(basename $0)" [-p product] [-t type] [-v vcore] [ -l path ]\n\t
<product> option:\n\t\t
1) ssc325 \n\t\t
2) ssd20x \n\t\t
3) ssd21x_uclibc \n\t\t
4) ssd20x_glibc \n\t\t
5) rv1109 \n\t
<type> option:\n\t\t
1) all \n\t\t
2) make \n\t

<vcore>     :copy vcore lib \n\t
<path>      :Address for file generation, Default ./out 例：/home/fanvil/ssc325 \n
"

BASE_DIR=`pwd`
MKRULE_DIR=$BASE_DIR/mkrules
INSTALL_PATH=$BASE_DIR/out
DEFAULT_PATH="no"

if [ $# -lt 2 ];then
    echo -e $USAGE
    exit 0
fi

while true
do
    case "$1" in
        -p|--product)
            PRODUCT_NAME=$2
            shift 2
            ;;
        -t|--type)
            BUILD_TYPE=$2
            shift 2
            ;;
        -l|--path)
            INSTALL_PATH=$2
            shift 2
            ;;
        -v|--vcore)
            VCORE_COPY="yes"
            shift   
            ;;   
        --)
            shift
            break
            ;;
        *)
            break
            ;;
    esac
done

if [ $INSTALL_PATH == "$BASE_DIR/out" ];then
    if [ -d $INSTALL_PATH ];then
        rm -rf $INSTALL_PATH
    fi
    mkdir $INSTALL_PATH
    DEFAULT_PATH="yes"
fi

function mkrules_make()
{
    cd $MKRULE_DIR
    if [ -f "$PRODUCT_NAME""_config.mk" ];then
        COMPILE_OPTION_FILE="$PRODUCT_NAME""_config.mk"
    else
        echo "Product:  mkrules file does not exist!!"
        exit -1
    fi

    echo "---------------------we will use compile option file:$COMPILE_OPTION_FILE-------------------------------------"

    if [ -f "$COMPILE_OPTION_FILE" ];then
            #Create common.mk to support multi comiple option
            if [ -f $BASE_DIR/common.mk ];then
                rm $BASE_DIR/common.mk
            fi

            touch $BASE_DIR/common.mk

            while read line
            do
            if [ ${line:0:1} != "#" ];then
                    if [ ${line##*=} == "1" ];then
                        option_name=`echo $line | cut -d "=" -f1`
                        #remove the space of the option_name
                        option=`echo $option_name | cut -d " " -f1`
                        echo "DEFS+=-D$option" >> $BASE_DIR/common.mk
                    fi
                fi
            done < $COMPILE_OPTION_FILE
    else
            echo "there is no $PRODUCT_NAME config file !!!!!! please check it!"
            exit -1
    fi
}

function set_product_info()
{
    case "$1" in
    "ssc325")
    COMPILE_PREFIX=arm-buildroot-linux-uclibcgnueabihf
    ENGIN_BASH=I10V/platform/$1
    ;;
    "ssd20x")
    COMPILE_PREFIX=arm-linux-gnueabihf
    INDEX=8.2.1
    ENGIN_BASH=fv_app/x_app/platform/embed
    ;;
    "ssd21x_glibc")
    COMPILE_PREFIX=arm-linux-gnueabihf
    INDEX=9.1.0
    ENGIN_BASH=fv_app/x_app/platform/embed
    ;;
	"ssd21x_uclibc")
    COMPILE_PREFIX=arm-sigmastar-linux-uclibcgnueabihf
    INDEX=uclibc_9.1.0
    ENGIN_BASH=fv_app/x_app/platform/embed
    ;;
    "rv1109")
    COMPILE_PREFIX=arm-linux-gnueabihf
    ENGIN_BASH=device/I10V/platform/$1
    ;;
    esac
} 

function vsot_compile()
{
    cd $BASE_DIR
    autoreconf --install
	cd $BASE_DIR/build/linux/$PRODUCT_NAME

    if [ $DEFAULT_PATH == "no" ];then   
        ../../../configure --host=$COMPILE_PREFIX  --enable-$PRODUCT_NAME --prefix=$INSTALL_PATH/$ENGIN_BASH
    else
        ../../../configure --host=$COMPILE_PREFIX  --enable-$PRODUCT_NAME --prefix=$INSTALL_PATH
    fi
}

function vsot_make()
{
    cd $BASE_DIR/build/linux/$PRODUCT_NAME
    make && make install || exit
	
    if [ $DEFAULT_PATH == "no" ];then    
	    mv $INSTALL_PATH/$ENGIN_BASH/lib/lib* $INSTALL_PATH/$ENGIN_BASH/lib/$INDEX  > /dev/null 2>&1
    fi
}

function platformLib_copy()
{
    cd $BASE_DIR/vcore
    tar -xvf $(ls | grep tar.gz) > /dev/null 2>&1

    sudo $COMPILE_PREFIX-strip lib/*.so* 

    #vsot平台库更新
	cp -drf include/*   $BASE_DIR/platform/linux/$PRODUCT_NAME/include
	cp -drf lib/*   $BASE_DIR/platform/linux/$PRODUCT_NAME/lib

    #工程平台库更新
    if [ $DEFAULT_PATH == "no" ];then
        cp -drf lib/*   $INSTALL_PATH/$ENGIN_BASH/lib/$INDEX
        cp -drf include/*   $INSTALL_PATH/$ENGIN_BASH/include/
    fi
}


function main()
{
    mkrules_make

    if [ "$VCORE_COPY" == "yes" ];then
        echo "platform lib copy"
        platformLib_copy $2
    fi

    case "$1" in
    "make")
        vsot_make
    ;;
	"all")
		vsot_compile
		vsot_make
    ;;
    esac
}


if [ "$PRODUCT_NAME" != "" ];then
    set_product_info $PRODUCT_NAME
fi

main $BUILD_TYPE $INSTALL_PATH 