S=/tmp/claude-0/s/409333587856/scratchpad/tts
cd $S; (nice -n 19 bash run.sh 0/2 & nice -n 19 bash run.sh 1/2 & wait)
