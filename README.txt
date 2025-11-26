一、配置常用的环境变量
二、sudo chmod +x run_hpcc.sh
三、执行 ./run_hpcc.sh
四、Tips
   1、执行结束后，结尾会生成测试结果总结
  passNum=69 buildFailNum=0 dirNotFoundNum=0 allNum=20 executableCount=69
  Final result:
  Passed tests: 69
  Failed tests: 0
  Directory not found: 0
  Total projects: 20
  Total executables run: 69
   有失败的case，可以手动进行测试debug
   
   2、samples中存放着hpcc samples的所有case；来源有两个，一是安装sdk后/opt/hpcc/samples，二是restricted/samples
     hpcc_sample/samples已经存放所有的case
     
   3、测试脚本已写好是在samples/文件夹中进行测试，如需更改，可以更改脚本
   # 获取脚本所在目录的绝对路径
   SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
   SAMPLES_DIR="${SCRIPT_DIR}/samples"
   
   4、当前log输出在~/目录下，如需修改，可以更改脚本
   如：echo "[$last_dir] ${case_name}/${executable} result pass (exit code: $ret)" | tee -a ~/out_run.log
   
   5、测试结果是统计了所有可执行的文件的执行结果，如10_hcSPARSE_Libraries中就包含了多个case
   
   6、测试结束之后没有进行make clean；如需再次手动执行，则先进行make clean相关操作
   

