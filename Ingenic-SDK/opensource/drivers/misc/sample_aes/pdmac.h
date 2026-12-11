#ifndef __PDMAC__H__
#define __PDMAC__H__

#define PDMA_P		0xb3420000
#define DMA_DSAn		0x00
#define DMA_DTAn		0x04
#define DMA_DTCn		0x08
#define DMA_DRTn		0x0C
#define DMA_DCSn		0x10
#define DMA_DCMn		0x14
#define DMA_DDAn		0x18
#define DMA_DSDn		0x1C
#define DMA_DMACn		0x1000
#define DMA_READBIT(reg, bit, width)		(((reg)>>(bit))&(~((~0)<<(width))))
#define u32 unsigned int

#define DMADSA(chn,pdmacreg_v)		(*(volatile u32*)((pdmacreg_v)+(DMA_DSAn)+(chn)*0x20))
#define DMADTA(chn,pdmacreg_v)		(*(volatile u32*)((pdmacreg_v)+(DMA_DTAn)+(chn)*0x20))
#define DMADTC(chn,pdmacreg_v)		(*(volatile u32*)((pdmacreg_v)+(DMA_DTCn)+(chn)*0x20))
#define DMADRT(chn,pdmacreg_v)		(*(volatile u32*)((pdmacreg_v)+(DMA_DRTn)+(chn)*0x20))
#define DMADCS(chn,pdmacreg_v)		(*(volatile u32*)((pdmacreg_v)+(DMA_DCSn)+(chn)*0x20))
#define DMADCM(chn,pdmacreg_v)		(*(volatile u32*)((pdmacreg_v)+(DMA_DCMn)+(chn)*0x20))
#define DMADDA(chn,pdmacreg_v)		(*(volatile u32*)((pdmacreg_v)+(DMA_DDAn)+(chn)*0x20))
#define DMADSD(chn,pdmacreg_v)		(*(volatile u32*)((pdmacreg_v)+(DMA_DSDn)+(chn)*0x20))
#define DMADMAC(pdmacreg_v)			(*(volatile u32*)((pdmacreg_v)+(DMA_DMACn)))

struct aes_pdma_para {
    dma_addr_t data_addr;
	int len;
};

#endif
