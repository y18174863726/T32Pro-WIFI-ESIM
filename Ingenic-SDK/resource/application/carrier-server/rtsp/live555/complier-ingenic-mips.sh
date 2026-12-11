#!/bin/sh

set -e

install_dir="5.4.0_mxu2_cve2"

cleanup_build_outputs() {
	rm -f Makefile
	rm -f BasicUsageEnvironment/Makefile BasicUsageEnvironment/*.o BasicUsageEnvironment/libBasicUsageEnvironment.a
	rm -f UsageEnvironment/Makefile UsageEnvironment/*.o UsageEnvironment/libUsageEnvironment.a
	rm -f groupsock/Makefile groupsock/*.o groupsock/libgroupsock.a
	rm -f liveMedia/Makefile liveMedia/*.o liveMedia/libliveMedia.a
	rm -f testProgs/Makefile testProgs/*.o
	rm -f testProgs/MPEG2TransportStreamIndexer testProgs/openRTSP testProgs/playSIP
	rm -f testProgs/registerRTSPStream testProgs/sapWatch testProgs/testAMRAudioStreamer
	rm -f testProgs/testDVVideoStreamer testProgs/testH264VideoStreamer
	rm -f testProgs/testH264VideoToTransportStream testProgs/testH265VideoStreamer
	rm -f testProgs/testH265VideoToTransportStream testProgs/testMKVStreamer
	rm -f testProgs/testMP3Receiver testProgs/testMP3Streamer
	rm -f testProgs/testMPEG1or2AudioVideoStreamer
	rm -f testProgs/testMPEG1or2ProgramToTransportStream
	rm -f testProgs/testMPEG1or2Splitter testProgs/testMPEG1or2VideoReceiver
	rm -f testProgs/testMPEG1or2VideoStreamer testProgs/testMPEG2TransportReceiver
	rm -f testProgs/testMPEG2TransportStreamTrickPlay testProgs/testMPEG2TransportStreamer
	rm -f testProgs/testMPEG4VideoStreamer testProgs/testOggStreamer
	rm -f testProgs/testOnDemandRTSPServer testProgs/testRTSPClient
	rm -f testProgs/testRelay testProgs/testReplicator testProgs/testWAVAudioStreamer
	rm -f testProgs/vobStreamer
	rm -f mediaServer/Makefile mediaServer/*.o mediaServer/live555MediaServer
	rm -f proxyServer/Makefile proxyServer/*.o proxyServer/live555ProxyServer
	rm -rf BasicUsageEnvironment/_install_glibc BasicUsageEnvironment/_install_uclibc
	rm -rf UsageEnvironment/_install_glibc UsageEnvironment/_install_uclibc
	rm -rf groupsock/_install_glibc groupsock/_install_uclibc
	rm -rf liveMedia/_install_glibc liveMedia/_install_uclibc
	rm -rf testProgs/_install_glibc testProgs/_install_uclibc
	rm -rf mediaServer/_install_glibc mediaServer/_install_uclibc
	rm -rf proxyServer/_install_glibc proxyServer/_install_uclibc
}

trap cleanup_build_outputs EXIT

./genMakefiles mips-linux-gnu
make clean
make -j8
make install DESTDIR=_install_glibc
cp groupsock/_install_glibc/usr/local/include/groupsock prebuilt/${install_dir}/include/ -r
cp groupsock/_install_glibc/usr/local/lib/libgroupsock.a prebuilt/${install_dir}/lib/glibc

cp UsageEnvironment/_install_glibc/usr/local/include/UsageEnvironment prebuilt/${install_dir}/include/ -r
cp UsageEnvironment/_install_glibc/usr/local/lib/libUsageEnvironment.a prebuilt/${install_dir}/lib/glibc

cp liveMedia/_install_glibc/usr/local/include/liveMedia prebuilt/${install_dir}/include/ -r
cp liveMedia/_install_glibc/usr/local/lib/libliveMedia.a prebuilt/${install_dir}/lib/glibc

cp BasicUsageEnvironment/_install_glibc/usr/local/include/BasicUsageEnvironment prebuilt/${install_dir}/include/ -r
cp BasicUsageEnvironment/_install_glibc/usr/local/lib/libBasicUsageEnvironment.a prebuilt/${install_dir}/lib/glibc

./genMakefiles mips-linux-gnu-uclibc
make clean
make -j8
make install DESTDIR=_install_uclibc

cp groupsock/_install_uclibc/usr/local/include/groupsock prebuilt/${install_dir}/include/ -r
cp groupsock/_install_uclibc/usr/local/lib/libgroupsock.a prebuilt/${install_dir}/lib/uclibc

cp UsageEnvironment/_install_uclibc/usr/local/include/UsageEnvironment prebuilt/${install_dir}/include/ -r
cp UsageEnvironment/_install_uclibc/usr/local/lib/libUsageEnvironment.a prebuilt/${install_dir}/lib/uclibc

cp liveMedia/_install_uclibc/usr/local/include/liveMedia prebuilt/${install_dir}/include/ -r
cp liveMedia/_install_uclibc/usr/local/lib/libliveMedia.a prebuilt/${install_dir}/lib/uclibc

cp BasicUsageEnvironment/_install_uclibc/usr/local/include/BasicUsageEnvironment prebuilt/${install_dir}/include/ -r
cp BasicUsageEnvironment/_install_uclibc/usr/local/lib/libBasicUsageEnvironment.a prebuilt/${install_dir}/lib/uclibc

cleanup_build_outputs
