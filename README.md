# MLP_Accelerator
## Solution1(Baseline)
For the first layer, HLS automatically unrolls the seven-feature dot product and flattens the sample/neuron loops into 128 pipelined iterations. The second layer is similar. Two layers run sequentially. 
