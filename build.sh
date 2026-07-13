#!/bin/bash

# set -x
USAGE="Useage:\n\t ./"$(basename $0)" [-p product] [-t type] [-v vcore]\n\t
<product> option:\n\t\t
1) ssc325 \n\t\t
2) ssd20x \n\t\t
3) ssd21x_uclibc \n\t\t
4) ssd21x_glibc \n\t\t
5) rv1109 \n\t\t
6) ssd20x-awtk \n\t\t
7) ssc377d \n\t
8) rk3506 \n\t\t

<type> option:\n\t\t
1) all \n\t\t
2) make \n\t

<vcore>     :copy vcore lib \n\t
<path>      :Address for file generation, Default platform/product 例：/home/fanvil/ssc325 \n\t

rk3506(without option -l)\n\t\t
"

BASE_DIR=`pwd`
MKRULE_DIR=$BASE_DIR/mkrules
INSTALL_PATH=
MODEL_PATH=
INDEX=
VCORE_PATH=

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
        -v|--vcore)
            VCORE_COPY="yes"
            shift   
            ;;
        -l|--path)
            MODEL_PATH=$2
            shift 2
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
    "rk3506")
    COMPILE_PREFIX=arm-buildroot-linux-gnueabihf
    ;;
    "ssc325")
    COMPILE_PREFIX=arm-buildroot-linux-uclibcgnueabihf
    ENGIN_BASH=I10V/platform/$1
    ;;
    "ssd20x")
    COMPILE_PREFIX=arm-linux-gnueabihf
    ENGIN_BASH=fv_app/x_app/platform/$1
    ;;
    "ssd21x_glibc")
    COMPILE_PREFIX=arm-linux-gnueabihf
    ENGIN_BASH=fv_app/x_app/platform/$1
    ;;
    "ssd21x_uclibc")
    COMPILE_PREFIX=arm-sigmastar-linux-uclibcgnueabihf
    ENGIN_BASH=fv_app/x_app/platform/$1
    ;;
    "rv1109")
    COMPILE_PREFIX=arm-linux-gnueabihf
    ENGIN_BASH=device/I10V/platform/$1
    ;;
    "ssd20x-awtk")
    COMPILE_PREFIX=arm-linux-gnueabihf
    INDEX=8.2.1
    ENGIN_BASH=fv_app/x_app_2.0/xapp/vsot/
    ENGIN_PLATFORM_BASH=fv_app/x_app_2.0/xapp/platform/embed
    PRODUCT_NAME=ssd20x
    ;;
    "ssd20x_Platform4")
    COMPILE_PREFIX=arm-linux-gnueabihf
    INDEX=8.2.1_Platform4.0
    ENGIN_BASH=fv_app/x_app_2.0/xapp/vsot/
    ENGIN_PLATFORM_BASH=fv_app/x_app_2.0/xapp/platform/embed
    PRODUCT_NAME=ssd20x_Platform4
    ;;
    "ssc377d")
    COMPILE_PREFIX=arm-sigmastar-linux-uclibcgnueabihf
    ENGIN_BASH=I10V/platform/$1
    ;;

    esac
}

function vsot_compile()
{
    cd $BASE_DIR
    autoreconf --install
   	 cd $BASE_DIR/build/linux/$PRODUCT_NAME
    make distclean
   
    ../../../configure --host="$COMPILE_PREFIX" --enable-"$PRODUCT_NAME" --prefix=$INSTALL_PATH CFLAGS="-g -O0 -Wall"
}

function vsot_make()
{
    cd $BASE_DIR/build/linux/$PRODUCT_NAME
    make && make install || exit

    if [ "$MODEL_PATH" != "" ] && [ "$INDEX" != "" ];then
        mv $INSTALL_PATH/lib/lib* $INSTALL_PATH/lib/$INDEX/
    fi

    cd $BASE_DIR
    ./getxml.sh $PRODUCT_NAME
}

function platformLib_copy()
{
    cd $BASE_DIR/vcore
    tar -xvf $(ls | grep tar.gz) > /dev/null 2>&1

    #vsot平台库更新
	cp -drf include/*   $BASE_DIR/platform/$PRODUCT_NAME/include
	cp -drf lib/*   $BASE_DIR/platform/$PRODUCT_NAME/lib

    if [ "$MODEL_PATH" != "" ];then
        if [ "$ENGIN_PLATFORM_BASH" != "" ] && [ "$INDEX" != "" ];then
            VCORE_PATH=$MODEL_PATH/$ENGIN_PLATFORM_BASH/
            cp -drf include/*   $INSTALL_PATH/include/
            cp -drf lib/*   $INSTALL_PATH/lib/$INDEX/
        else
            cp -drf include/*   $INSTALL_PATH/include
            cp -drf lib/*   $INSTALL_PATH/lib
        fi
    fi
}

function main()
{
    mkrules_make

    if [ "$MODEL_PATH" == "" ] || [ "$ENGIN_BASH" == "" ];then
        INSTALL_PATH=$BASE_DIR/platform/$PRODUCT_NAME
    else
        INSTALL_PATH=$MODEL_PATH/$ENGIN_BASH
    fi

    if [ "$VCORE_COPY" == "yes" ];then
        echo "platform lib copy"
        platformLib_copy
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

main $BUILD_TYPE 
