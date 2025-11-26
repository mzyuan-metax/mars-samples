	     Open Fabrics Enterprise Distribution (OFED)
                	Performance Tests README



===============================================================================
### Benchmarks Description
===============================================================================

The benchmarks generate a synthetic stream of operations, which is very useful
for hardware and software benchmarking and analysis.
The benchmarks are not designed to emulate any real application traffic.
Real application traffic may be affected by many parameters, and hence
might not be predictable based only on the results of those benchmarks.

ib_send_lat 	latency test with send transactions
ib_send_bw 	bandwidth test with send transactions
ib_write_lat 	latency test with RDMA write transactions
ib_write_bw 	bandwidth test with RDMA write transactions
ib_read_lat 	latency test with RDMA read transactions
ib_read_bw 	bandwidth test with RDMA read transactions
ib_atomic_lat	latency test with atomic transactions
ib_atomic_bw 	bandwidth test with atomic transactions

Raw Ethernet interface benchmarks:
raw_ethernet_send_lat  latency test over raw Ethernet interface
raw_ethernet_send_bw   bandwidth test over raw Ethernet interface

===============================================================================
### Running Tests
===============================================================================

Prerequisites:
	kernel 2.6
	(kernel module) matches libibverbs
	(kernel module) matches librdmacm
	(kernel module) matches libibumad
	(kernel module) matches libmath (lm)
	(linux kernel module) matches pciutils (lpci).

Server:		./<test name> <options>
Client:		./<test name> <options> <server IP address>

		o  <server address> is IPv4 or IPv6 address. You can use the IPoIB
                   address if IPoIB is configured.
		o  --help lists the available <options>

  *** IMPORTANT NOTE:
      The SAME OPTIONS must be passed to both server and client.

Common Options to all tests:
----------------------------
  * -h, --help				Display this help message screen
  * -p, --port=<port>			Listen on/connect to port <port> (default: 18515)
  * -R, --rdma_cm			Connect QPs with rdma_cm and run test on those QPs
  * -z, --comm_rdma_cm			Communicate with rdma_cm module to exchange data - use regular QPs.
  * -m, --mtu=<mtu>			QP Mtu size (default: active_mtu from ibv_devinfo)
  * -c, --connection=<type>		Connection type RC/UC/UD/XRC/DC/SRD (default RC).
  * -d, --ib-dev=<dev>			Use IB device <dev> (default: first device found)
  * -i, --ib-port=<port>		Use network port <port> of IB device (default: 1)
  * -s, --size=<size>			Size of message to exchange (default: 1)
  * -a, --all				Run sizes from 2 till 2^23
  * -n, --iters=<iters>			Number of exchanges (at least 100, default: 1000)
  * -x, --gid-index=<index>		Test uses GID with GID index taken from command
  * -V, --version			Display version number
  * -e, --events			Sleep on CQ events (default poll)
  * -F, --CPU-freq			Do not fail even if cpufreq_ondemand module
  * -I, --inline_size=<size>		Max size of message to be sent in inline mode
  * -u, --qp-timeout=<timeout>		QP timeout = (4 uSec)*(2^timeout) (default: 14)
  * -S, --sl=<sl>			Service Level (default 0)
  * -r, --rx-depth=<dep>		Receive queue depth (default 600)

Options for latency tests:
--------------------------

  * -C, --report-cycles			Report times in CPU cycle units
  * -H, --report-histogram		Print out all results (Default: summary only)
  * -U, --report-unsorted		Print out unsorted results (default sorted)

Options for BW tests:
---------------------

  * -b, --bidirectional			Measure bidirectional bandwidth (default uni)
  * -N, --no peak-bw			Cancel peak-bw calculation (default with peak-bw)
  * -Q, --cq-mod			Generate Cqe only after <cq-mod> completion
  * -t, --tx-depth=<dep>		Size of tx queue (default: 128)
  * -O, --dualport			Run test in dual-port mode (2 QPs). Both ports must be active (default OFF)
  * -D, --duration=<sec> 		Run test for <sec> period of seconds
  * -f, --margin=<sec> 			When in Duration, measure results within margins (default: 2)
  * -l, --post_list=<list size>		Post list of send WQEs of <list size> size (instead of single post)
  * --recv_post_list=<list size>	Post list of receive WQEs of <list size> size (instead of single post)
  * -q, --qp=<num of qp's>		Num of QPs running in the process (default: 1)
  * --run_infinitely			Run test until interrupted by user, print results every 5 seconds

SEND tests (ib_send_lat or ib_send_bw) flags:
---------------------------------------------

  * -r, --rx-depth=<dep>		Size of receive queue (default: 512 in BW test)
  * -g, --mcg=<num_of_qps> 		Send messages to multicast group with <num_of_qps> qps attached to it
  * -M, --MGID=<multicast_gid>		In multicast, uses <multicast_gid> as the group MGID

ATOMIC tests (ib_atomic_lat or ib_atomic_bw) flags:
---------------------------------------------------

  * -A, --atomic_type=<type>		type of atomic operation from {CMP_AND_SWAP,FETCH_AND_ADD}
  * -o, --outs=<num>			Number of outstanding read/atomic requests - also on READ tests

Options for raw_ethernet_send_bw:
---------------------------------
  * -B, --source_mac			source MAC address by this format XX:XX:XX:XX:XX:XX (default take the MAC address form GID)
  * -E, --dest_mac			destination MAC address by this format XX:XX:XX:XX:XX:XX **MUST** be entered
  * -J, --server_ip			server ip address by this format X.X.X.X (using to send packets with IP header)
  * -j, --client_ip			client ip address by this format X.X.X.X (using to send packets with IP header)
  * -K, --server_port			server udp port number (using to send packets with UDP header)
  * -k, --client_port			client udp port number (using to send packets with UDP header)
  * -Z, --server			choose server side for the current machine (--server/--client must be selected)
  * -P, --client			choose client side for the current machine (--server/--client must be selected)

----------------------------------------------
Special feature detailed explanation in tests:
----------------------------------------------

  1. Usage of post_list feature (-l, --post_list=<list size> and --recv_post_list=<list size>)
     In this case, each QP will prepare <list size> WQEs (instead of 1), and will chain them to each other.
     In chaining we mean allocating <list_size> array, and setting 'next' pointer of each WQE in the array
     to point to the following element in the array. the last WQE in the array will point to NULL.
     In this case, when posting the first WQE in the list, will instruct the HW to post all of those WQEs.
     Which means each post send/recv will post <list_size> messages.
     This feature is good if we want to know the maximum message rate of QPs in a single process.
     Since we are limited to SW posts (for example, on post_send ~ 10 Mpps, since we have ~ 500 ns between
     each SW post_send), we can see the true HW message rate when setting <list_size> of 64 (for example)
     since it's not depended on SW limitations.

  2. RDMA Connected Mode (CM)
     You can add the "-R" flag to all tests to connect the QPs from each side with the rdma_cm library.
     In this case, the library will connect the QPs and will use the IPoIB interface for doing it.
     It helps when you don't have Ethernet connection between the 2 nodes.
     You must supply the IPoIB interface as the server IP.

  3. Multicast support in ib_send_lat and in ib_send_bw
     Send tests have built in feature of testing multicast performance, in verbs level.
     You can use "-g" to specify the number of QPs to attach to this multicast group.
     "-M" flag allows you to choose the multicast group address.

  4. GPUDirect usage:
     To utilize GPUDirect feature, perftest should be compiled as:
     ./autogen.sh && ./configure --enable-hpcc --with-hpcc=${HPCC_PATH} && make -j

     Thus --use_hpcc=<gpu_index> flag will be available to add to a command line:
     ./ib_write_bw -d ib_dev --use_hpcc=<gpu index> -a
     in client.sh，command line parameter ip address is needed.
     and in server.sh, ip address is not needed.
