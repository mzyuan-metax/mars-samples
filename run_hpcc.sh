#!/bin/bash

# 初始化计数器
passNum=0
allNum=0
buildFailNum=0
dirNotFoundNum=0
executableCount=0

# 获取脚本所在目录的绝对路径
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
SAMPLES_DIR="${SCRIPT_DIR}/samples"

# 清空或创建日志文件
> ~/out_run.log
> ~/out_build_error.log
> ~/result_summary.log

# 查找所有包含Makefile或CMakeLists.txt的项目目录
all_project_dirs=$(
    find "${SAMPLES_DIR}" -type d \( -name "Common" -o -name "mccl_tests" -o -name "build" \) -prune -o \
    \( -exec test -f {}/Makefile -o -f {}/CMakeLists.txt \; -print \) | sort
)

for case_dir in ${all_project_dirs[@]}
do
    case_name=$(basename "${case_dir}")
    last_dir=$(basename $(dirname "${case_dir}"))
    
    echo "Processing: ${case_dir}"
    
    # 初始化返回值
    ret=0
    currentExecutableCount=0
    
    if [[ ! -d "${case_dir}" ]]; then
        ret=-10001
        ((dirNotFoundNum++))
        echo "[$last_dir] ${case_name} result directory_not_found (exit code: $ret)" | tee -a ~/out_build_error.log
        ((allNum++))
        continue
    fi
    
    cd "${case_dir}" || {
        ret=-10001
        ((dirNotFoundNum++))
        echo "[$last_dir] ${case_name} result directory_not_found (exit code: $ret)" | tee -a ~/out_build_error.log
        ((allNum++))
        continue
    }
    
    # 特殊处理：10_mcSPARSE_Libraries和10_hcSPARSE_Libraries下的项目强制使用Makefile
    if [[ "$last_dir" == "10_mcSPARSE_Libraries" || "$last_dir" == "10_hcSPARSE_Libraries" ]]; then
        echo "Special case: Forcing Makefile usage for ${last_dir} projects"
        if [[ -f Makefile ]]; then
            # Makefile项目流程
            echo "Using Makefile build system (forced)"
            
            # 删除现有的build目录
            [[ -d build ]] && rm -rf build
            
            if make clean && make; then
                # 检查是否创建了build目录
                if [[ -d build ]]; then
                    cd build
                    # 在build目录中查找可执行文件
                    executables=$(find . -maxdepth 1 -type f -executable ! -name "Makefile" ! -name "*.md" ! -name "*.cpp" ! -name "*.h" | sort)
                    
                    if [[ -n "$executables" ]]; then
                        for executable in ${executables[@]}; do
                            echo "Running executable: ${executable}"
                            ((currentExecutableCount++))
                            ((executableCount++))
                            
                            timeout 180s ./${executable}
                            ret=$?
                            
                            if [[ $ret -eq 0 ]]; then
                                echo "[$last_dir] ${case_name}/build/${executable} result pass (exit code: $ret)" | tee -a ~/out_run.log
                                ((passNum++))
                            else
                                echo "[$last_dir] ${case_name}/build/${executable} result fail (exit code: $ret)" | tee -a ~/out_build_error.log
                                ((buildFailNum++))
                            fi
                        done
                    else
                        ret=-10000
                        ((buildFailNum++))
                    fi
                    cd ..
                else
                    ret=-10000
                    ((buildFailNum++))
                fi
            else
                ret=-10000
                ((buildFailNum++))
            fi
        else
            ret=-10000
            ((buildFailNum++))
        fi
    else
        # 正常处理流程
        # 判断使用哪种构建系统（优先CMake）
        if [[ -f CMakeLists.txt ]]; then
            # CMake项目流程
            echo "Using CMake build system"
            [[ -d build ]] && rm -rf build
            mkdir -p build
            cd build
            
            if cmake .. && make; then
                # 查找所有生成的可执行文件（排除特定文件类型）
                executables=$(find . -maxdepth 1 -type f -executable ! -name "*.cmake" ! -name "CMake*" ! -name "Makefile" ! -name "*.md" ! -name "*.cpp" ! -name "*.h" | sort)
                
                if [[ -n "$executables" ]]; then
                    for executable in ${executables[@]}; do
                        echo "Running executable: ${executable}"
                        ((currentExecutableCount++))
                        ((executableCount++))
                        
                        # 运行测试并获取返回值
                        timeout 180s ./${executable}
                        ret=$?
                        
                        # 记录单个可执行文件的结果
                        if [[ $ret -eq 0 ]]; then
                            echo "[$last_dir] ${case_name}/${executable} result pass (exit code: $ret)" | tee -a ~/out_run.log
                            ((passNum++))
                        else
                            echo "[$last_dir] ${case_name}/${executable} result fail (exit code: $ret)" | tee -a ~/out_build_error.log
                            ((buildFailNum++))
                        fi
                    done
                else
                    ret=-10000
                    ((buildFailNum++))
                fi
            else
                ret=-10000
                ((buildFailNum++))
            fi
            
            cd ..
        elif [[ -f Makefile ]]; then
            # Makefile项目流程
            echo "Using Makefile build system"
            if make clean && make; then
                # 查找生成的可执行文件（排除特定文件类型）
                if [[ -f ./${case_name} ]]; then
                    executables="./${case_name}"
                else
                    executables=$(find . -maxdepth 1 -type f -executable ! -name "Makefile" ! -name "*.md" ! -name "*.cpp" ! -name "*.h" | sort)
                fi
                
                if [[ -n "$executables" ]]; then
                    for executable in ${executables[@]}; do
                        echo "Running executable: ${executable}"
                        ((currentExecutableCount++))
                        ((executableCount++))
                        
                        timeout 180s ${executable}
                        ret=$?
                        
                        if [[ $ret -eq 0 ]]; then
                            echo "[$last_dir] ${case_name}/${executable} result pass (exit code: $ret)" | tee -a ~/out_run.log
                            ((passNum++))
                        else
                            echo "[$last_dir] ${case_name}/${executable} result fail (exit code: $ret)" | tee -a ~/out_build_error.log
                            ((buildFailNum++))
                        fi
                    done
                else
                    ret=-10000
                    ((buildFailNum++))
                fi
            else
                ret=-10000
                ((buildFailNum++))
            fi
        else
            ret=-10000
            ((buildFailNum++))
        fi
    fi
    
    # 记录项目整体结果
    if [[ $currentExecutableCount -gt 0 ]]; then
        ((allNum++))
        if [[ $ret -eq 0 ]]; then
            echo "[$last_dir] ${case_name} overall_result pass (last exit code: $ret)" | tee -a ~/out_run.log
        else
            echo "[$last_dir] ${case_name} overall_result fail (last exit code: $ret)" | tee -a ~/out_build_error.log
        fi
    else
        ((allNum++))
        if [[ $ret -eq -10000 ]]; then
            echo "[$last_dir] ${case_name} result build_fail (exit code: $ret)" | tee -a ~/out_build_error.log
        elif [[ $ret -eq -10001 ]]; then
            echo "[$last_dir] ${case_name} result directory_not_found" | tee -a ~/out_build_error.log
        fi
    fi
    
    cd - > /dev/null
done

# 输出最终统计结果
echo "passNum=$passNum buildFailNum=$buildFailNum dirNotFoundNum=$dirNotFoundNum allNum=$allNum executableCount=$executableCount" | tee -a ~/result_summary.log
echo "Final result:"
echo "  Passed tests: $passNum"
echo "  Failed tests: $buildFailNum"
echo "  Directory not found: $dirNotFoundNum"
echo "  Total projects: $allNum"
echo "  Total executables run: $executableCount"
