#ifndef _ATBM_CFG80211_EX_H_
#define _ATBM_CFG80211_EX_H_

#define IEEE80211_HT_MCS_MASK_LEN		10
#define IEEE80211_HE_PPE_THRES_MAX_LEN		25


struct ieee80211_he_cap_elem_export {
	u8 mac_cap_info[6];
	u8 phy_cap_info[11];
} __packed;


struct ieee80211_he_mcs_nss_supp_export {
	__le16 rx_mcs_80;
	__le16 tx_mcs_80;
	__le16 rx_mcs_160;
	__le16 tx_mcs_160;
	__le16 rx_mcs_80p80;
	__le16 tx_mcs_80p80;
} __packed;


struct ieee80211_sta_he_cap_export {
	bool has_he;
	struct ieee80211_he_cap_elem_export he_cap_elem;
	struct ieee80211_he_mcs_nss_supp_export he_mcs_nss_supp;
	u8 ppe_thres[IEEE80211_HE_PPE_THRES_MAX_LEN];
};


struct ieee80211_he_6ghz_capa_export {
	/* uses IEEE80211_HE_6GHZ_CAP_* below */
	__le16 capa;
} __packed;


struct ieee80211_sband_iftype_data_export {
    u16 types_mask;
    struct ieee80211_sta_he_cap_export he_cap;
    struct ieee80211_he_6ghz_capa_export he_6ghz_capa;
    struct {
            const u8 *data;
            unsigned int len; 
    } vendor_elems;
};


enum nl80211_band_export {
	NL80211_BAND_2,
	NL80211_BAND_5,
	NL80211_BAND_60,
	NL80211_BAND_6,
	NL80211_BAND_S1,

	NUM_NL80211_BAND_S,
};


enum nl80211_dfs_state_export {
	NL80211_DFS_USABLE_0,
	NL80211_DFS_UNAVAILABLE_1,
	NL80211_DFS_AVAILABLE_2,
};

enum ieee80211_edmg_bw_config_export {
	IEEE80211_EDMG_BW_CONFIG_exp_4	= 4,
	IEEE80211_EDMG_BW_CONFIG_exp_5	= 5,
	IEEE80211_EDMG_BW_CONFIG_exp_6	= 6,
	IEEE80211_EDMG_BW_CONFIG_exp_7	= 7,
	IEEE80211_EDMG_BW_CONFIG_exp_8	= 8,
	IEEE80211_EDMG_BW_CONFIG_exp_9	= 9,
	IEEE80211_EDMG_BW_CONFIG_exp_10	= 10,
	IEEE80211_EDMG_BW_CONFIG_exp_11	= 11,
	IEEE80211_EDMG_BW_CONFIG_exp_12	= 12,
	IEEE80211_EDMG_BW_CONFIG_exp_13	= 13,
	IEEE80211_EDMG_BW_CONFIG_exp_14	= 14,
	IEEE80211_EDMG_BW_CONFIG_exp_15	= 15,
};



struct ieee80211_channel_export {
	enum nl80211_band_export band;
	u32 center_freq;
	u16 freq_offset;
	u16 hw_value;
	u32 flags;
	int max_antenna_gain;
	int max_power;
	int max_reg_power;
	bool beacon_found;
	u32 orig_flags;
	int orig_mag, orig_mpwr;
	enum nl80211_dfs_state_export dfs_state;
	unsigned long dfs_state_entered;
	unsigned int dfs_cac_ms;
};


struct ieee80211_rate_export {
	u32 flags;
	u16 bitrate;
	u16 hw_value, hw_value_short;
};

#if 0

struct ieee80211_mcs_info {
	u8 rx_mask[IEEE80211_HT_MCS_MASK_LEN];
	__le16 rx_highest;
	u8 tx_params;
	u8 reserved[3];
} __packed;

struct ieee80211_vht_mcs_info {
	__le16 rx_mcs_map;
	__le16 rx_highest;
	__le16 tx_mcs_map;
	__le16 tx_highest;
} __packed;


struct ieee80211_sta_ht_cap {
	u16 cap; /* use IEEE80211_HT_CAP_ */
	bool ht_supported;
	u8 ampdu_factor;
	u8 ampdu_density;
	struct ieee80211_mcs_info mcs;
};



struct ieee80211_sta_vht_cap {
	bool vht_supported;
	u32 cap; /* use IEEE80211_VHT_CAP_ */
	struct ieee80211_vht_mcs_info vht_mcs;
};
#endif


struct ieee80211_sta_s1g_cap_export {
	bool s1g;
	u8 cap[10]; /* use S1G_CAPAB_ */
	u8 nss_mcs[5];
};



struct ieee80211_edmg_export {
	u8 channels;
	enum ieee80211_edmg_bw_config_export bw_config;
};


struct ieee80211_supported_band_export {
	struct ieee80211_channel_export *channels;
	struct ieee80211_rate_export *bitrates;
	enum nl80211_band_export band;
	int n_channels;
	int n_bitrates;
	struct ieee80211_sta_ht_cap ht_cap;
	struct ieee80211_sta_vht_cap vht_cap;
	struct ieee80211_sta_s1g_cap_export s1g_cap;
	struct ieee80211_edmg_export edmg_cap;
	u16 n_iftype_data;
	const struct ieee80211_sband_iftype_data_export *iftype_data;
};
#endif // _ATBM_CFG80211_EX_H_