# Vision Pilot

这是一个通过视频输入最终搭建起l2自动驾驶的模拟pipeline，并且在pipeline 过程中逐步深入中间件的使用理解与实现



## step1
第一阶段引入了ffmpeg视频输入模块


## 演进规划

见 [Pipeline 演进规划](./PIPELINE_ROADMAP.md)。当前先接入同步消费者，建立帧数和像素校验基线，再接入 `ChunkPool`。