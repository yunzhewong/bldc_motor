sudo modprobe -r cdc_acm || (sudo rmmod cdc_acm && sudo modprobe -r cdc_acm)
sudo modprobe cdc_acm 
