#include <stdio.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
#include <assert.h>
int main(int argc,char **argv) {
    assert(argc > 1);
    for(int i = 1; i < argc; i++){
        AVFormatContext *input = NULL;
        assert(avformat_open_input(&input,argv[i],NULL,NULL) == 0);
        assert(avformat_find_stream_info(input,NULL) >= 0);
        assert(input->nb_streams == 2);
        AVCodecContext *ctx[2] = {};
        for(int j=0;j<2;j++) {
            AVCodecParameters *p = input->streams[j]->codecpar;
            const AVCodec *codec = avcodec_find_decoder(p->codec_id);
            assert(codec);
            ctx[j] = avcodec_alloc_context3(codec);
            assert(avcodec_parameters_to_context(ctx[j],p)==0);
            assert(avcodec_open2(ctx[j],codec,NULL) == 0);
            printf("stream %d %s ",j,codec->name);
        }
        assert(ctx[0]->width == 1280 && ctx[0]->height == 720);
        assert(ctx[1]->sample_rate == 48000);
        struct SwsContext *sws = sws_getContext(1280,720,ctx[0]->pix_fmt,1280,720,AV_PIX_FMT_BGR0,SWS_POINT,0,0,0);
        assert(sws);
        uint8_t *dst[4]; int stride[4];
        assert(av_image_alloc(dst, stride, 1280,720, AV_PIX_FMT_BGR0,1) > 0);
        struct SwrContext *swr = NULL;
        assert(swr_alloc_set_opts2(&swr, &ctx[1]->ch_layout,AV_SAMPLE_FMT_S16,48000,&ctx[1]->ch_layout,ctx[1]->sample_fmt,48000,0,NULL) == 0);
        assert(swr_init(swr)==0);
        AVPacket *packet = av_packet_alloc();
        AVFrame *frame = av_frame_alloc();
        int count=0, samples=0,rc;
        while ((rc = av_read_frame(input,packet)) == 0) {
            const int s=packet->stream_index;
            assert(avcodec_send_packet(ctx[s],packet)==0);
            av_packet_unref(packet);
            while(avcodec_receive_frame(ctx[s],frame)==0){
                if(s==0){
                    assert(sws_scale(sws, (const uint8_t *const*)frame->data, frame->linesize,0,720,dst,stride)==720);
                    count++;
                } else {
                    uint8_t *buf = av_malloc(4*frame->nb_samples);
                    assert(swr_convert(swr,&buf,frame->nb_samples,(const uint8_t *const*)frame->data,frame->nb_samples)==frame->nb_samples);
                    samples += frame->nb_samples;
                    av_free(buf);
                }
                av_frame_unref(frame);
            }
        }
        assert(rc == AVERROR_EOF);
        assert(count==input->streams[0]->nb_frames);
        assert(samples==input->streams[1]->nb_frames);
        printf("decoded %d frames, %d samples/channel, %.3fs\n",count,samples,input->duration/(double)AV_TIME_BASE);
        av_packet_free(&packet);
        av_frame_free(&frame);
        av_free(dst[0]);
        sws_freeContext(sws);
        swr_free(&swr);
        for(int j=0;j<2;j++)avcodec_free_context(&ctx[j]);
        avformat_close_input(&input);
    }
}
