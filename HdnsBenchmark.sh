#! /bin/bash
# Programming and idea by : Iman Homayouni
# GitLab : http://gitlab.homayouni.info/
# Email : iman@homayouni.info
# Last update : Wed, 29 Oct 2025 17:55:45
# Hdns-Benchmark [main branch]
# -------------------------------------------------------------------------------------------------------- #

# checking directory
[ "$(pwd)" != "/opt/Hdns-Benchmark" ] && echo -e "[!] You are not in /opt/Hdns-Benchmark" && exit 1

# change dir to temp
cd /tmp/

# download check-root-privilege project
git -c http.sslVerify=false clone https://gitlab.homayouni.info/homayouni/check-root-privilege -b main

# run check-root-privilege script
bash check-root-privilege/check-root-privilege.sh &> /dev/null
[ "$?" != "0" ] && echo 'Permission denied. use root user' && exit 1

# download find-os-version project
git -c http.sslVerify=false clone https://gitlab.homayouni.info/homayouni/find-os-version -b main

# run find-os-version script
bash find-os-version/find-os-version.sh | grep -i 'noble\|jammy\|focal' &> /dev/null
[ "$?" != "0" ] && echo 'Only noble distribution [Linux Ubuntu 24.04] supported' && exit 1

# back to orig dir
cd /opt/Hdns-Benchmark/

# check gcc installation
which /usr/bin/gcc &> /dev/null
if [ "$?" != "0" ] ; then
    # update apt packages and install gcc
    apt-get update
    apt-get install -y gcc
fi

# compile program
gcc -O3 -pthread -std=c11 -Wall -Wextra HdnsBenchmarkV2.c -o HdnsBenchmarkV2
gcc -O3 -pthread -std=c11 -Wall -Wextra HdnsBenchmarkV1.c -o HdnsBenchmarkV1

# print msg on terminal
echo "[>] --------------------------------------------------------------------------------------- [<]"
echo "[>]  _   _     _                 ____                  _                          _    "
echo "[>] | | | | __| |_ __  ___      | __ )  ___ _ __   ___| |__  _ __ ___   __ _ _ __| | __"
echo "[>] | |_| |/ _\` | '_ \/ __|_____|  _ \ / _ \ '_ \ / __| '_ \| '_ \` _ \ / _\` | '__| |/ /"
echo "[>] |  _  | (_| | | | \__ \_____| |_) |  __/ | | | (__| | | | | | | | | (_| | |  |   < "
echo '[>] |_| |_|\__,_|_| |_|___/     |____/ \___|_| |_|\___|_| |_|_| |_| |_|\__,_|_|  |_|\_\'
echo "[>]"
echo "[>] Binary V1 store in : /opt/HdnsBenchmark/HdnsBenchmarkV1"
echo "[>] Binary V2 store in : /opt/HdnsBenchmark/HdnsBenchmarkV2"
echo "[>] Usage : ./HdnsBenchmarkV1 <server_ip> <threads> <duration_sec>"
echo "[>] Usage : ./HdnsBenchmarkV2 <server_ip> <threads> <duration_sec>"
echo "[>] --------------------------------------------------------------------------------------- [<]"
