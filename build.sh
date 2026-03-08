#!/bin/bash

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# 默认构建类型
BUILD_TYPE=${BUILD_TYPE:-Release}
BUILD_DIR="build"
JOBS=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

# 帮助信息
usage() {
    echo "用法: $0 [选项]"
    echo "选项:"
    echo "  -d, --debug      调试构建 (Debug)"
    echo "  -r, --release    发布构建 (Release) [默认]"
    echo "  -c, --clean      清理构建目录"
    echo "  -t, --test       构建后运行测试"
    echo "  -h, --help       显示帮助"
    exit 0
}

# 清理函数
clean_build() {
    echo -e "${YELLOW}清理构建目录...${NC}"
    rm -rf "$BUILD_DIR"
    echo -e "${GREEN}清理完成${NC}"
    exit 0
}

# 解析参数
while [[ $# -gt 0 ]]; do
    case $1 in
        -d|--debug) BUILD_TYPE="Debug"; shift ;;
        -r|--release) BUILD_TYPE="Release"; shift ;;
        -c|--clean) clean_build ;;
        -t|--test) RUN_TEST=1; shift ;;
        -h|--help) usage ;;
        *) echo "未知选项: $1"; usage ;;
    esac
done

echo "========================================"
echo "构建类型: $BUILD_TYPE"
echo "并行任务: $JOBS"
echo "========================================"

# 创建构建目录
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# 配置
echo -e "${YELLOW}配置项目...${NC}"
cmake -DCMAKE_BUILD_TYPE="$BUILD_TYPE" -G Ninja .. || {
    echo -e "${RED}配置失败${NC}"
    exit 1
}

# 构建
echo -e "${YELLOW}开始构建...${NC}"
ninja -j"$JOBS" || {
    echo -e "${RED}构建失败${NC}"
    exit 1
}

echo -e "${GREEN}构建成功!${NC}"

echo -e "${YELLOW}运行程序...${NC}"
./my_project

# 运行测试
if [[ $RUN_TEST -eq 1 ]]; then
    echo -e "${YELLOW}运行测试...${NC}"
    ctest --output-on-failure || {
        echo -e "${RED}测试失败${NC}"
        exit 1
    }
    echo -e "${GREEN}测试通过!${NC}"
fi

cd ..
echo -e "${GREEN}全部完成!${NC}"
