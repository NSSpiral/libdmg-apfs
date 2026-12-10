/*
 * apfs_format.h
 * apfs-tool
 *
 * On-disk structures of the Apple File System, as described in Apple's
 * "Apple File System Reference" (2020-06-22). Every multi-byte integer is
 * stored little-endian on disk; use the apfs_le* helpers in apfs.h to access
 * fields portably.
 */

#ifndef APFS_FORMAT_H
#define APFS_FORMAT_H

#include <stdint.h>

#pragma pack(push, 1)

typedef uint64_t paddr_t;
typedef uint64_t oid_t;
typedef uint64_t xid_t;

typedef struct {
	paddr_t pr_start_paddr;
	uint64_t pr_block_count;
} prange_t;

typedef uint8_t apfs_uuid_t[16];

/* Objects */

#define MAX_CKSUM_SIZE 8

typedef struct {
	uint64_t o_cksum;
	oid_t o_oid;
	xid_t o_xid;
	uint32_t o_type;
	uint32_t o_subtype;
} obj_phys_t;

#define OID_NX_SUPERBLOCK 1
#define OID_INVALID 0ULL
#define OID_RESERVED_COUNT 1024

#define OBJECT_TYPE_MASK 0x0000ffff
#define OBJECT_TYPE_FLAGS_MASK 0xffff0000
#define OBJ_STORAGETYPE_MASK 0xc0000000
#define OBJECT_TYPE_FLAGS_DEFINED_MASK 0xf8000000

#define OBJECT_TYPE_NX_SUPERBLOCK 0x00000001
#define OBJECT_TYPE_BTREE 0x00000002
#define OBJECT_TYPE_BTREE_NODE 0x00000003
#define OBJECT_TYPE_SPACEMAN 0x00000005
#define OBJECT_TYPE_SPACEMAN_CAB 0x00000006
#define OBJECT_TYPE_SPACEMAN_CIB 0x00000007
#define OBJECT_TYPE_SPACEMAN_BITMAP 0x00000008
#define OBJECT_TYPE_SPACEMAN_FREE_QUEUE 0x00000009
#define OBJECT_TYPE_EXTENT_LIST_TREE 0x0000000a
#define OBJECT_TYPE_OMAP 0x0000000b
#define OBJECT_TYPE_CHECKPOINT_MAP 0x0000000c
#define OBJECT_TYPE_FS 0x0000000d
#define OBJECT_TYPE_FSTREE 0x0000000e
#define OBJECT_TYPE_BLOCKREFTREE 0x0000000f
#define OBJECT_TYPE_SNAPMETATREE 0x00000010
#define OBJECT_TYPE_NX_REAPER 0x00000011
#define OBJECT_TYPE_NX_REAP_LIST 0x00000012
#define OBJECT_TYPE_OMAP_SNAPSHOT 0x00000013
#define OBJECT_TYPE_EFI_JUMPSTART 0x00000014
#define OBJECT_TYPE_FUSION_MIDDLE_TREE 0x00000015
#define OBJECT_TYPE_NX_FUSION_WBC 0x00000016
#define OBJECT_TYPE_NX_FUSION_WBC_LIST 0x00000017
#define OBJECT_TYPE_ER_STATE 0x00000018
#define OBJECT_TYPE_GBITMAP 0x00000019
#define OBJECT_TYPE_GBITMAP_TREE 0x0000001a
#define OBJECT_TYPE_GBITMAP_BLOCK 0x0000001b
#define OBJECT_TYPE_ER_RECOVERY_BLOCK 0x0000001c
#define OBJECT_TYPE_SNAP_META_EXT 0x0000001d
#define OBJECT_TYPE_INTEGRITY_META 0x0000001e
#define OBJECT_TYPE_FEXT_TREE 0x0000001f
#define OBJECT_TYPE_RESERVED_20 0x00000020
#define OBJECT_TYPE_INVALID 0x00000000
#define OBJECT_TYPE_TEST 0x000000ff
#define OBJECT_TYPE_CONTAINER_KEYBAG 0x6b657973 /* 'keys' */
#define OBJECT_TYPE_VOLUME_KEYBAG 0x72656373 /* 'recs' */
#define OBJECT_TYPE_MEDIA_KEYBAG 0x6d6b6579 /* 'mkey' */

#define OBJ_VIRTUAL 0x00000000
#define OBJ_EPHEMERAL 0x80000000
#define OBJ_PHYSICAL 0x40000000
#define OBJ_NOHEADER 0x20000000
#define OBJ_ENCRYPTED 0x10000000
#define OBJ_NONPERSISTENT 0x08000000

/* EFI jumpstart */

#define NX_EFI_JUMPSTART_MAGIC 0x5244534A /* 'JSDR' */
#define NX_EFI_JUMPSTART_VERSION 1

typedef struct {
	obj_phys_t nej_o;
	uint32_t nej_magic;
	uint32_t nej_version;
	uint32_t nej_efi_file_len;
	uint32_t nej_num_extents;
	uint64_t nej_reserved[16];
	prange_t nej_rec_extents[];
} nx_efi_jumpstart_t;

/* Container */

#define NX_MAGIC 0x4253584E /* 'NXSB' */
#define NX_MAX_FILE_SYSTEMS 100
#define NX_EPH_INFO_COUNT 4
#define NX_EPH_MIN_BLOCK_COUNT 8
#define NX_MAX_FILE_SYSTEM_EPH_STRUCTS 4
#define NX_TX_MIN_CHECKPOINT_COUNT 4
#define NX_EPH_INFO_VERSION_1 1

#define NX_RESERVED_1 0x00000001LL
#define NX_RESERVED_2 0x00000002LL
#define NX_CRYPTO_SW 0x00000004LL

#define NX_FEATURE_DEFRAG 0x0000000000000001ULL
#define NX_FEATURE_LCFD 0x0000000000000002ULL

#define NX_INCOMPAT_VERSION1 0x0000000000000001ULL
#define NX_INCOMPAT_VERSION2 0x0000000000000002ULL
#define NX_INCOMPAT_FUSION 0x0000000000000100ULL

#define NX_MINIMUM_BLOCK_SIZE 4096
#define NX_DEFAULT_BLOCK_SIZE 4096
#define NX_MAXIMUM_BLOCK_SIZE 65536
#define NX_MINIMUM_CONTAINER_SIZE 1048576

#define NX_CNTR_OBJ_CKSUM_SET 0
#define NX_CNTR_OBJ_CKSUM_FAIL 1
#define NX_NUM_COUNTERS 32

typedef struct {
	obj_phys_t nx_o;                          /* 0x000 */
	uint32_t nx_magic;                        /* 0x020 */
	uint32_t nx_block_size;                   /* 0x024 */
	uint64_t nx_block_count;                  /* 0x028 */
	uint64_t nx_features;                     /* 0x030 */
	uint64_t nx_readonly_compatible_features; /* 0x038 */
	uint64_t nx_incompatible_features;        /* 0x040 */
	apfs_uuid_t nx_uuid;                      /* 0x048 */
	oid_t nx_next_oid;                        /* 0x058 */
	xid_t nx_next_xid;                        /* 0x060 */
	uint32_t nx_xp_desc_blocks;               /* 0x068 */
	uint32_t nx_xp_data_blocks;               /* 0x06c */
	paddr_t nx_xp_desc_base;                  /* 0x070 */
	paddr_t nx_xp_data_base;                  /* 0x078 */
	uint32_t nx_xp_desc_next;                 /* 0x080 */
	uint32_t nx_xp_data_next;                 /* 0x084 */
	uint32_t nx_xp_desc_index;                /* 0x088 */
	uint32_t nx_xp_desc_len;                  /* 0x08c */
	uint32_t nx_xp_data_index;                /* 0x090 */
	uint32_t nx_xp_data_len;                  /* 0x094 */
	oid_t nx_spaceman_oid;                    /* 0x098 */
	oid_t nx_omap_oid;                        /* 0x0a0 */
	oid_t nx_reaper_oid;                      /* 0x0a8 */
	uint32_t nx_test_type;                    /* 0x0b0 */
	uint32_t nx_max_file_systems;             /* 0x0b4 */
	oid_t nx_fs_oid[NX_MAX_FILE_SYSTEMS];     /* 0x0b8 */
	uint64_t nx_counters[NX_NUM_COUNTERS];    /* 0x3d8 */
	prange_t nx_blocked_out_prange;           /* 0x4d8 */
	oid_t nx_evict_mapping_tree_oid;          /* 0x4e8 */
	uint64_t nx_flags;                        /* 0x4f0 */
	paddr_t nx_efi_jumpstart;                 /* 0x4f8 */
	apfs_uuid_t nx_fusion_uuid;               /* 0x500 */
	prange_t nx_keylocker;                    /* 0x510 */
	uint64_t nx_ephemeral_info[NX_EPH_INFO_COUNT]; /* 0x520 */
	oid_t nx_test_oid;                        /* 0x540 */
	oid_t nx_fusion_mt_oid;                   /* 0x548 */
	oid_t nx_fusion_wbc_oid;                  /* 0x550 */
	prange_t nx_fusion_wbc;                   /* 0x558 */
	uint64_t nx_newest_mounted_version;       /* 0x568 */
	prange_t nx_mkb_locker;                   /* 0x570 */
} nx_superblock_t;

typedef struct {
	uint32_t cpm_type;
	uint32_t cpm_subtype;
	uint32_t cpm_size;
	uint32_t cpm_pad;
	oid_t cpm_fs_oid;
	oid_t cpm_oid;
	paddr_t cpm_paddr;
} checkpoint_mapping_t;

#define CHECKPOINT_MAP_LAST 0x00000001

typedef struct {
	obj_phys_t cpm_o;
	uint32_t cpm_flags;
	uint32_t cpm_count;
	checkpoint_mapping_t cpm_map[];
} checkpoint_map_phys_t;

/* Object maps */

typedef struct {
	obj_phys_t om_o;
	uint32_t om_flags;
	uint32_t om_snap_count;
	uint32_t om_tree_type;
	uint32_t om_snapshot_tree_type;
	oid_t om_tree_oid;
	oid_t om_snapshot_tree_oid;
	xid_t om_most_recent_snap;
	xid_t om_pending_revert_min;
	xid_t om_pending_revert_max;
} omap_phys_t;

typedef struct {
	oid_t ok_oid;
	xid_t ok_xid;
} omap_key_t;

typedef struct {
	uint32_t ov_flags;
	uint32_t ov_size;
	paddr_t ov_paddr;
} omap_val_t;

typedef struct {
	uint32_t oms_flags;
	uint32_t oms_pad;
	oid_t oms_oid;
} omap_snapshot_t;

#define OMAP_MANUALLY_MANAGED 0x00000001
#define OMAP_ENCRYPTING 0x00000002
#define OMAP_DECRYPTING 0x00000004
#define OMAP_KEYROLLING 0x00000008
#define OMAP_CRYPTO_GENERATION 0x00000010

#define OMAP_VAL_DELETED 0x00000001
#define OMAP_VAL_SAVED 0x00000002
#define OMAP_VAL_ENCRYPTED 0x00000004
#define OMAP_VAL_NOHEADER 0x00000008
#define OMAP_VAL_CRYPTO_GENERATION 0x00000010

#define OMAP_SNAPSHOT_DELETED 0x00000001
#define OMAP_SNAPSHOT_REVERTED 0x00000002

/* B-trees */

typedef struct {
	uint16_t off;
	uint16_t len;
} nloc_t;

typedef struct {
	nloc_t k;
	nloc_t v;
} kvloc_t;

typedef struct {
	uint16_t k;
	uint16_t v;
} kvoff_t;

typedef struct {
	obj_phys_t btn_o;
	uint16_t btn_flags;
	uint16_t btn_level;
	uint32_t btn_nkeys;
	nloc_t btn_table_space;
	nloc_t btn_free_space;
	nloc_t btn_key_free_list;
	nloc_t btn_val_free_list;
	uint64_t btn_data[];
} btree_node_phys_t;

#define BTNODE_ROOT 0x0001
#define BTNODE_LEAF 0x0002
#define BTNODE_FIXED_KV_SIZE 0x0004
#define BTNODE_HASHED 0x0008
#define BTNODE_NOHEADER 0x0010
#define BTNODE_CHECK_KOFF_INVAL 0x8000

#define BTREE_NODE_SIZE_DEFAULT 4096
#define BTREE_NODE_MIN_ENTRY_COUNT 4
#define BTOFF_INVALID 0xffff

typedef struct {
	uint32_t bt_flags;
	uint32_t bt_node_size;
	uint32_t bt_key_size;
	uint32_t bt_val_size;
} btree_info_fixed_t;

typedef struct {
	btree_info_fixed_t bt_fixed;
	uint32_t bt_longest_key;
	uint32_t bt_longest_val;
	uint64_t bt_key_count;
	uint64_t bt_node_count;
} btree_info_t;

#define BTREE_UINT64_KEYS 0x00000001
#define BTREE_SEQUENTIAL_INSERT 0x00000002
#define BTREE_ALLOW_GHOSTS 0x00000004
#define BTREE_EPHEMERAL 0x00000008
#define BTREE_PHYSICAL 0x00000010
#define BTREE_NONPERSISTENT 0x00000020
#define BTREE_KV_NONALIGNED 0x00000040
#define BTREE_HASHED 0x00000080
#define BTREE_NOHEADER 0x00000100

#define BTREE_NODE_HASH_SIZE_MAX 64

typedef struct {
	oid_t binv_child_oid;
	uint8_t binv_child_hash[BTREE_NODE_HASH_SIZE_MAX];
} btn_index_node_val_t;

/* Volumes */

#define APFS_MAGIC 0x42535041 /* 'APSB' */
#define APFS_MAX_HIST 8
#define APFS_VOLNAME_LEN 256
#define APFS_MODIFIED_NAMELEN 32

typedef struct {
	uint8_t id[APFS_MODIFIED_NAMELEN];
	uint64_t timestamp;
	xid_t last_xid;
} apfs_modified_by_t;

typedef struct {
	uint16_t major_version;
	uint16_t minor_version;
	uint32_t cpflags;
	uint32_t persistent_class;
	uint32_t key_os_version;
	uint16_t key_revision;
	uint16_t unused;
} wrapped_meta_crypto_state_t;

typedef struct {
	obj_phys_t apfs_o;                              /* 0x000 */
	uint32_t apfs_magic;                            /* 0x020 */
	uint32_t apfs_fs_index;                         /* 0x024 */
	uint64_t apfs_features;                         /* 0x028 */
	uint64_t apfs_readonly_compatible_features;     /* 0x030 */
	uint64_t apfs_incompatible_features;            /* 0x038 */
	uint64_t apfs_unmount_time;                     /* 0x040 */
	uint64_t apfs_fs_reserve_block_count;           /* 0x048 */
	uint64_t apfs_fs_quota_block_count;             /* 0x050 */
	uint64_t apfs_fs_alloc_count;                   /* 0x058 */
	wrapped_meta_crypto_state_t apfs_meta_crypto;   /* 0x060 */
	uint32_t apfs_root_tree_type;                   /* 0x074 */
	uint32_t apfs_extentref_tree_type;              /* 0x078 */
	uint32_t apfs_snap_meta_tree_type;              /* 0x07c */
	oid_t apfs_omap_oid;                            /* 0x080 */
	oid_t apfs_root_tree_oid;                       /* 0x088 */
	oid_t apfs_extentref_tree_oid;                  /* 0x090 */
	oid_t apfs_snap_meta_tree_oid;                  /* 0x098 */
	xid_t apfs_revert_to_xid;                       /* 0x0a0 */
	oid_t apfs_revert_to_sblock_oid;                /* 0x0a8 */
	uint64_t apfs_next_obj_id;                      /* 0x0b0 */
	uint64_t apfs_num_files;                        /* 0x0b8 */
	uint64_t apfs_num_directories;                  /* 0x0c0 */
	uint64_t apfs_num_symlinks;                     /* 0x0c8 */
	uint64_t apfs_num_other_fsobjects;              /* 0x0d0 */
	uint64_t apfs_num_snapshots;                    /* 0x0d8 */
	uint64_t apfs_total_blocks_alloced;             /* 0x0e0 */
	uint64_t apfs_total_blocks_freed;               /* 0x0e8 */
	apfs_uuid_t apfs_vol_uuid;                      /* 0x0f0 */
	uint64_t apfs_last_mod_time;                    /* 0x100 */
	uint64_t apfs_fs_flags;                         /* 0x108 */
	apfs_modified_by_t apfs_formatted_by;           /* 0x110 */
	apfs_modified_by_t apfs_modified_by[APFS_MAX_HIST]; /* 0x140 */
	uint8_t apfs_volname[APFS_VOLNAME_LEN];         /* 0x2c0 */
	uint32_t apfs_next_doc_id;                      /* 0x3c0 */
	uint16_t apfs_role;                             /* 0x3c4 */
	uint16_t reserved;                              /* 0x3c6 */
	xid_t apfs_root_to_xid;                         /* 0x3c8 */
	oid_t apfs_er_state_oid;                        /* 0x3d0 */
	uint64_t apfs_cloneinfo_id_epoch;               /* 0x3d8 */
	uint64_t apfs_cloneinfo_xid;                    /* 0x3e0 */
	oid_t apfs_snap_meta_ext_oid;                   /* 0x3e8 */
	apfs_uuid_t apfs_volume_group_id;               /* 0x3f0 */
	oid_t apfs_integrity_meta_oid;                  /* 0x400 */
	oid_t apfs_fext_tree_oid;                       /* 0x408 */
	uint32_t apfs_fext_tree_type;                   /* 0x410 */
	uint32_t reserved_type;                         /* 0x414 */
	oid_t reserved_oid;                             /* 0x418 */
	uint64_t apfs_doc_id_index_xid;                 /* 0x420 */
	uint32_t apfs_doc_id_index_flags;               /* 0x428 */
	uint32_t apfs_doc_id_tree_type;                 /* 0x42c */
	oid_t apfs_doc_id_tree_oid;                     /* 0x430 */
	oid_t apfs_prev_doc_id_tree_oid;                /* 0x438 */
	uint64_t apfs_doc_id_fixup_cursor;              /* 0x440 */
	oid_t apfs_sec_root_tree_oid;                   /* 0x448 */
	uint32_t apfs_sec_root_tree_type;               /* 0x450 */
} apfs_superblock_t;

#define APFS_FS_UNENCRYPTED 0x00000001LL
#define APFS_FS_EFFACEABLE 0x00000002LL
#define APFS_FS_RESERVED_4 0x00000004LL
#define APFS_FS_ONEKEY 0x00000008LL
#define APFS_FS_SPILLEDOVER 0x00000010LL
#define APFS_FS_RUN_SPILLOVER_CLEANER 0x00000020LL
#define APFS_FS_ALWAYS_CHECK_EXTENTREF 0x00000040LL
#define APFS_FS_PREVIOUSLY_SEALED 0x00000080LL
#define APFS_FS_PFK 0x00000100LL
#define APFS_FS_UNKNOWN_200 0x00000200LL

#define APFS_VOLUME_ENUM_SHIFT 6
#define APFS_VOL_ROLE_NONE 0x0000
#define APFS_VOL_ROLE_SYSTEM 0x0001
#define APFS_VOL_ROLE_USER 0x0002
#define APFS_VOL_ROLE_RECOVERY 0x0004
#define APFS_VOL_ROLE_VM 0x0008
#define APFS_VOL_ROLE_PREBOOT 0x0010
#define APFS_VOL_ROLE_INSTALLER 0x0020
#define APFS_VOL_ROLE_DATA (1 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_BASEBAND (2 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_UPDATE (3 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_XART (4 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_HARDWARE (5 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_BACKUP (6 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_RESERVED_7 (7 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_RESERVED_8 (8 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_ENTERPRISE (9 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_RESERVED_10 (10 << APFS_VOLUME_ENUM_SHIFT)
#define APFS_VOL_ROLE_PRELOGIN (11 << APFS_VOLUME_ENUM_SHIFT)

#define APFS_FEATURE_DEFRAG_PRERELEASE 0x00000001LL
#define APFS_FEATURE_HARDLINK_MAP_RECORDS 0x00000002LL
#define APFS_FEATURE_DEFRAG 0x00000004LL
#define APFS_FEATURE_STRICTATIME 0x00000008LL
#define APFS_FEATURE_VOLGRP_SYSTEM_INO_SPACE 0x00000010LL

#define APFS_INCOMPAT_CASE_INSENSITIVE 0x00000001LL
#define APFS_INCOMPAT_DATALESS_SNAPS 0x00000002LL
#define APFS_INCOMPAT_ENC_ROLLED 0x00000004LL
#define APFS_INCOMPAT_NORMALIZATION_INSENSITIVE 0x00000008LL
#define APFS_INCOMPAT_INCOMPLETE_RESTORE 0x00000010LL
#define APFS_INCOMPAT_SEALED_VOLUME 0x00000020LL
#define APFS_INCOMPAT_PFK 0x00000040LL
#define APFS_INCOMPAT_EXTENT_PREALLOC_FLAG 0x00000080LL
#define APFS_INCOMPAT_SECONDARY_FSROOT 0x00000100LL

/* File-system objects */

typedef struct {
	uint64_t obj_id_and_type;
} j_key_t;

#define OBJ_ID_MASK 0x0fffffffffffffffULL
#define OBJ_TYPE_MASK 0xf000000000000000ULL
#define OBJ_TYPE_SHIFT 60

#define SYSTEM_OBJ_ID_MARK 0x0fffffff00000000ULL

typedef struct {
	j_key_t hdr;
} j_inode_key_t;

typedef struct {
	uint64_t parent_id;               /* 0x00 */
	uint64_t private_id;              /* 0x08 */
	uint64_t create_time;             /* 0x10 */
	uint64_t mod_time;                /* 0x18 */
	uint64_t change_time;             /* 0x20 */
	uint64_t access_time;             /* 0x28 */
	uint64_t internal_flags;          /* 0x30 */
	uint32_t nchildren_or_nlink;      /* 0x38 */
	uint32_t default_protection_class;/* 0x3c */
	uint32_t write_generation_counter;/* 0x40 */
	uint32_t bsd_flags;               /* 0x44 */
	uint32_t owner;                   /* 0x48 */
	uint32_t group;                   /* 0x4c */
	uint16_t mode;                    /* 0x50 */
	uint16_t pad1;                    /* 0x52 */
	uint64_t uncompressed_size;       /* 0x54 */
	uint8_t xfields[];                /* 0x5c */
} j_inode_val_t;

typedef struct {
	j_key_t hdr;
	uint16_t name_len;
	uint8_t name[];
} j_drec_key_t;

typedef struct {
	j_key_t hdr;
	uint32_t name_len_and_hash;
	uint8_t name[];
} j_drec_hashed_key_t;

#define J_DREC_LEN_MASK 0x000003ff
#define J_DREC_HASH_MASK 0xfffffc00
#define J_DREC_HASH_SHIFT 10

typedef struct {
	uint64_t file_id;
	uint64_t date_added;
	uint16_t flags;
	uint8_t xfields[];
} j_drec_val_t;

typedef struct {
	j_key_t hdr;
} j_dir_stats_key_t;

typedef struct {
	uint64_t num_children;
	uint64_t total_size;
	uint64_t chained_key;
	uint64_t gen_count;
} j_dir_stats_val_t;

typedef struct {
	j_key_t hdr;
	uint16_t name_len;
	uint8_t name[];
} j_xattr_key_t;

typedef struct {
	uint16_t flags;
	uint16_t xdata_len;
	uint8_t xdata[];
} j_xattr_val_t;

typedef enum {
	APFS_TYPE_ANY = 0,
	APFS_TYPE_SNAP_METADATA = 1,
	APFS_TYPE_EXTENT = 2,
	APFS_TYPE_INODE = 3,
	APFS_TYPE_XATTR = 4,
	APFS_TYPE_SIBLING_LINK = 5,
	APFS_TYPE_DSTREAM_ID = 6,
	APFS_TYPE_CRYPTO_STATE = 7,
	APFS_TYPE_FILE_EXTENT = 8,
	APFS_TYPE_DIR_REC = 9,
	APFS_TYPE_DIR_STATS = 10,
	APFS_TYPE_SNAP_NAME = 11,
	APFS_TYPE_SIBLING_MAP = 12,
	APFS_TYPE_FILE_INFO = 13,
	APFS_TYPE_MAX_VALID = 13,
	APFS_TYPE_MAX = 15,
	APFS_TYPE_INVALID = 15
} j_obj_types;

typedef enum {
	APFS_KIND_ANY = 0,
	APFS_KIND_NEW = 1,
	APFS_KIND_UPDATE = 2,
	APFS_KIND_DEAD = 3,
	APFS_KIND_UPDATE_REFCNT = 4,
	APFS_KIND_INVALID = 255
} j_obj_kinds;

/* Inode internal flags */
#define INODE_IS_APFS_PRIVATE 0x00000001
#define INODE_MAINTAIN_DIR_STATS 0x00000002
#define INODE_DIR_STATS_ORIGIN 0x00000004
#define INODE_PROT_CLASS_EXPLICIT 0x00000008
#define INODE_WAS_CLONED 0x00000010
#define INODE_FLAG_UNUSED 0x00000020
#define INODE_HAS_SECURITY_EA 0x00000040
#define INODE_BEING_TRUNCATED 0x00000080
#define INODE_HAS_FINDER_INFO 0x00000100
#define INODE_IS_SPARSE 0x00000200
#define INODE_WAS_EVER_CLONED 0x00000400
#define INODE_ACTIVE_FILE_TRIMMED 0x00000800
#define INODE_PINNED_TO_MAIN 0x00001000
#define INODE_PINNED_TO_TIER2 0x00002000
#define INODE_HAS_RSRC_FORK 0x00004000
#define INODE_NO_RSRC_FORK 0x00008000
#define INODE_ALLOCATION_SPILLEDOVER 0x00010000
#define INODE_FAST_PROMOTE 0x00020000
#define INODE_HAS_UNCOMPRESSED_SIZE 0x00040000
#define INODE_IS_PURGEABLE 0x00080000
#define INODE_WANTS_TO_BE_PURGEABLE 0x00100000
#define INODE_IS_SYNC_ROOT 0x00200000
#define INODE_SNAPSHOT_COW_EXEMPTION 0x00400000

/* BSD flags (chflags) */
#define APFS_UF_NODUMP 0x00000001
#define APFS_UF_IMMUTABLE 0x00000002
#define APFS_UF_APPEND 0x00000004
#define APFS_UF_OPAQUE 0x00000008
#define APFS_UF_NOUNLINK 0x00000010
#define APFS_UF_COMPRESSED 0x00000020
#define APFS_UF_TRACKED 0x00000040
#define APFS_UF_DATAVAULT 0x00000080
#define APFS_UF_HIDDEN 0x00008000
#define APFS_SF_ARCHIVED 0x00010000
#define APFS_SF_IMMUTABLE 0x00020000
#define APFS_SF_APPEND 0x00040000
#define APFS_SF_RESTRICTED 0x00080000
#define APFS_SF_NOUNLINK 0x00100000
#define APFS_SF_FIRMLINK 0x00800000
#define APFS_SF_DATALESS 0x40000000

/* Extended attributes */
#define XATTR_DATA_STREAM 0x00000001
#define XATTR_DATA_EMBEDDED 0x00000002
#define XATTR_FILE_SYSTEM_OWNED 0x00000004
#define XATTR_RESERVED_8 0x00000008

#define XATTR_MAX_EMBEDDED_SIZE 3804
#define SYMLINK_EA_NAME "com.apple.fs.symlink"
#define FIRMLINK_EA_NAME "com.apple.fs.firmlink"
#define APFS_COW_EXEMPT_COUNT_NAME "com.apple.fs.cow-exempt-file-count"
#define DECMPFS_EA_NAME "com.apple.decmpfs"
#define RESOURCEFORK_EA_NAME "com.apple.ResourceFork"
#define SECURITY_EA_NAME "com.apple.system.Security"
#define FINDERINFO_EA_NAME "com.apple.FinderInfo"

/* Directory entry flags */
#define DREC_TYPE_MASK 0x000f
#define RESERVED_10 0x0010

/* Inode numbers */
#define INVALID_INO_NUM 0
#define ROOT_DIR_PARENT 1
#define ROOT_DIR_INO_NUM 2
#define PRIV_DIR_INO_NUM 3
#define SNAP_DIR_INO_NUM 6
#define PURGEABLE_DIR_INO_NUM 7
#define MIN_USER_INO_NUM 16
#define UNIFIED_ID_SPACE_MARK 0x0800000000000000ULL

/* File modes (portable, independent of the host's sys/stat.h) */
#define APFS_S_IFMT 0170000
#define APFS_S_IFIFO 0010000
#define APFS_S_IFCHR 0020000
#define APFS_S_IFDIR 0040000
#define APFS_S_IFBLK 0060000
#define APFS_S_IFREG 0100000
#define APFS_S_IFLNK 0120000
#define APFS_S_IFSOCK 0140000
#define APFS_S_IFWHT 0160000

#define APFS_DT_UNKNOWN 0
#define APFS_DT_FIFO 1
#define APFS_DT_CHR 2
#define APFS_DT_DIR 4
#define APFS_DT_BLK 6
#define APFS_DT_REG 8
#define APFS_DT_LNK 10
#define APFS_DT_SOCK 12
#define APFS_DT_WHT 14

/* Extended fields */

typedef struct {
	uint16_t xf_num_exts;
	uint16_t xf_used_data;
	uint8_t xf_data[];
} xf_blob_t;

typedef struct {
	uint8_t x_type;
	uint8_t x_flags;
	uint16_t x_size;
} x_field_t;

#define DREC_EXT_TYPE_SIBLING_ID 1

#define INO_EXT_TYPE_SNAP_XID 1
#define INO_EXT_TYPE_DELTA_TREE_OID 2
#define INO_EXT_TYPE_DOCUMENT_ID 3
#define INO_EXT_TYPE_NAME 4
#define INO_EXT_TYPE_PREV_FSIZE 5
#define INO_EXT_TYPE_RESERVED_6 6
#define INO_EXT_TYPE_FINDER_INFO 7
#define INO_EXT_TYPE_DSTREAM 8
#define INO_EXT_TYPE_RESERVED_9 9
#define INO_EXT_TYPE_DIR_STATS_KEY 10
#define INO_EXT_TYPE_FS_UUID 11
#define INO_EXT_TYPE_RESERVED_12 12
#define INO_EXT_TYPE_SPARSE_BYTES 13
#define INO_EXT_TYPE_RDEV 14
#define INO_EXT_TYPE_PURGEABLE_FLAGS 15
#define INO_EXT_TYPE_ORIG_SYNC_ROOT_ID 16

#define XF_DATA_DEPENDENT 0x0001
#define XF_DO_NOT_COPY 0x0002
#define XF_RESERVED_4 0x0004
#define XF_CHILDREN_INHERIT 0x0008
#define XF_USER_FIELD 0x0010
#define XF_SYSTEM_FIELD 0x0020
#define XF_RESERVED_40 0x0040
#define XF_RESERVED_80 0x0080

/* Data streams */

typedef struct {
	j_key_t hdr;
} j_phys_ext_key_t;

typedef struct {
	uint64_t len_and_kind;
	uint64_t owning_obj_id;
	int32_t refcnt;
} j_phys_ext_val_t;

#define PEXT_LEN_MASK 0x0fffffffffffffffULL
#define PEXT_KIND_MASK 0xf000000000000000ULL
#define PEXT_KIND_SHIFT 60
#define OWNING_OBJ_ID_INVALID (~0ULL)
#define OWNING_OBJ_ID_UNKNOWN (~1ULL)

typedef struct {
	j_key_t hdr;
	uint64_t logical_addr;
} j_file_extent_key_t;

typedef struct {
	uint64_t len_and_flags;
	uint64_t phys_block_num;
	uint64_t crypto_id;
} j_file_extent_val_t;

#define J_FILE_EXTENT_LEN_MASK 0x00ffffffffffffffULL
#define J_FILE_EXTENT_FLAG_MASK 0xff00000000000000ULL
#define J_FILE_EXTENT_FLAG_SHIFT 56
#define FEXT_CRYPTO_ID_IS_TWEAK 0x01

typedef struct {
	j_key_t hdr;
} j_dstream_id_key_t;

typedef struct {
	uint32_t refcnt;
} j_dstream_id_val_t;

typedef struct {
	uint64_t size;
	uint64_t alloced_size;
	uint64_t default_crypto_id;
	uint64_t total_bytes_written;
	uint64_t total_bytes_read;
} j_dstream_t;

typedef struct {
	uint64_t xattr_obj_id;
	j_dstream_t dstream;
} j_xattr_dstream_t;

/* Hard links */

typedef struct {
	j_key_t hdr;
	uint64_t sibling_id;
} j_sibling_key_t;

typedef struct {
	uint64_t parent_id;
	uint16_t name_len;
	uint8_t name[];
} j_sibling_val_t;

typedef struct {
	j_key_t hdr;
} j_sibling_map_key_t;

typedef struct {
	uint64_t file_id;
} j_sibling_map_val_t;

/* Snapshots */

typedef struct {
	j_key_t hdr;
} j_snap_metadata_key_t;

typedef struct {
	oid_t extentref_tree_oid;
	oid_t sblock_oid;
	uint64_t create_time;
	uint64_t change_time;
	uint64_t inum;
	uint32_t extentref_tree_type;
	uint32_t flags;
	uint16_t name_len;
	uint8_t name[];
} j_snap_metadata_val_t;

typedef struct {
	j_key_t hdr;
	uint16_t name_len;
	uint8_t name[];
} j_snap_name_key_t;

typedef struct {
	xid_t snap_xid;
} j_snap_name_val_t;

#define SNAP_META_PENDING_DATALESS 0x00000001
#define SNAP_META_MERGE_IN_PROGRESS 0x00000002

typedef struct {
	obj_phys_t sme_o;
	uint32_t sme_version;
	uint32_t sme_flags;
	xid_t sme_snap_xid;
	apfs_uuid_t sme_uuid;
	uint64_t sme_token;
} snap_meta_ext_obj_phys_t;

/* Sealed volumes */

typedef struct {
	obj_phys_t im_o;
	uint32_t im_version;
	uint32_t im_flags;
	uint32_t im_hash_type;
	uint32_t im_root_hash_offset;
	xid_t im_broken_xid;
	uint64_t im_reserved[9];
} integrity_meta_phys_t;

#define INTEGRITY_META_VERSION_INVALID 0
#define INTEGRITY_META_VERSION_1 1
#define INTEGRITY_META_VERSION_2 2
#define APFS_SEAL_BROKEN (1U << 0)

#define APFS_HASH_INVALID 0
#define APFS_HASH_SHA256 0x1
#define APFS_HASH_SHA512_256 0x2
#define APFS_HASH_SHA384 0x3
#define APFS_HASH_SHA512 0x4

#define APFS_HASH_CCSHA256_SIZE 32
#define APFS_HASH_CCSHA512_256_SIZE 32
#define APFS_HASH_CCSHA384_SIZE 48
#define APFS_HASH_CCSHA512_SIZE 64
#define APFS_HASH_MAX_SIZE 64

typedef struct {
	uint64_t private_id;
	uint64_t logical_addr;
} fext_tree_key_t;

typedef struct {
	uint64_t len_and_flags;
	uint64_t phys_block_num;
} fext_tree_val_t;

typedef struct {
	j_key_t hdr;
	uint64_t info_and_lba;
} j_file_info_key_t;

#define J_FILE_INFO_LBA_MASK 0x00ffffffffffffffULL
#define J_FILE_INFO_TYPE_MASK 0xff00000000000000ULL
#define J_FILE_INFO_TYPE_SHIFT 56
#define APFS_FILE_INFO_DATA_HASH 1

typedef struct {
	uint16_t hashed_len;
	uint8_t hash_size;
	uint8_t hash[];
} j_file_data_hash_val_t;

/* Space manager */

typedef struct {
	uint64_t ci_xid;
	uint64_t ci_addr;
	uint32_t ci_block_count;
	uint32_t ci_free_count;
	paddr_t ci_bitmap_addr;
} chunk_info_t;

typedef struct {
	obj_phys_t cib_o;
	uint32_t cib_index;
	uint32_t cib_chunk_info_count;
	chunk_info_t cib_chunk_info[];
} chunk_info_block_t;

typedef struct {
	obj_phys_t cab_o;
	uint32_t cab_index;
	uint32_t cab_cib_count;
	paddr_t cab_cib_addr[];
} cib_addr_block_t;

typedef struct {
	uint64_t sfqk_xid;
	paddr_t sfqk_paddr;
} spaceman_free_queue_key_t;

typedef struct {
	uint64_t sfq_count;
	oid_t sfq_tree_oid;
	xid_t sfq_oldest_xid;
	uint16_t sfq_tree_node_limit;
	uint16_t sfq_pad16;
	uint32_t sfq_pad32;
	uint64_t sfq_reserved;
} spaceman_free_queue_t;

typedef struct {
	uint64_t sm_block_count;
	uint64_t sm_chunk_count;
	uint32_t sm_cib_count;
	uint32_t sm_cab_count;
	uint64_t sm_free_count;
	uint32_t sm_addr_offset;
	uint32_t sm_reserved;
	uint64_t sm_reserved2;
} spaceman_device_t;

typedef struct {
	uint64_t saz_zone_start;
	uint64_t saz_zone_end;
} spaceman_allocation_zone_boundaries_t;

#define SM_ALLOCZONE_INVALID_END_BOUNDARY 0
#define SM_ALLOCZONE_NUM_PREVIOUS_BOUNDARIES 7

typedef struct {
	spaceman_allocation_zone_boundaries_t saz_current_boundaries;
	spaceman_allocation_zone_boundaries_t saz_previous_boundaries[SM_ALLOCZONE_NUM_PREVIOUS_BOUNDARIES];
	uint16_t saz_zone_id;
	uint16_t saz_previous_boundary_index;
	uint32_t saz_reserved;
} spaceman_allocation_zone_info_phys_t;

#define SD_MAIN 0
#define SD_TIER2 1
#define SD_COUNT 2

#define SM_DATAZONE_ALLOCZONE_COUNT 8

typedef struct {
	spaceman_allocation_zone_info_phys_t sdz_allocation_zones[SD_COUNT][SM_DATAZONE_ALLOCZONE_COUNT];
} spaceman_datazone_info_phys_t;

#define SFQ_IP 0
#define SFQ_MAIN 1
#define SFQ_TIER2 2
#define SFQ_COUNT 3

typedef struct {
	obj_phys_t sm_o;                          /* 0x000 */
	uint32_t sm_block_size;                   /* 0x020 */
	uint32_t sm_blocks_per_chunk;             /* 0x024 */
	uint32_t sm_chunks_per_cib;               /* 0x028 */
	uint32_t sm_cibs_per_cab;                 /* 0x02c */
	spaceman_device_t sm_dev[SD_COUNT];       /* 0x030 */
	uint32_t sm_flags;                        /* 0x090 */
	uint32_t sm_ip_bm_tx_multiplier;          /* 0x094 */
	uint64_t sm_ip_block_count;               /* 0x098 */
	uint32_t sm_ip_bm_size_in_blocks;         /* 0x0a0 */
	uint32_t sm_ip_bm_block_count;            /* 0x0a4 */
	paddr_t sm_ip_bm_base;                    /* 0x0a8 */
	paddr_t sm_ip_base;                       /* 0x0b0 */
	uint64_t sm_fs_reserve_block_count;       /* 0x0b8 */
	uint64_t sm_fs_reserve_alloc_count;       /* 0x0c0 */
	spaceman_free_queue_t sm_fq[SFQ_COUNT];   /* 0x0c8 */
	uint16_t sm_ip_bm_free_head;              /* 0x140 */
	uint16_t sm_ip_bm_free_tail;              /* 0x142 */
	uint32_t sm_ip_bm_xid_offset;             /* 0x144 */
	uint32_t sm_ip_bitmap_offset;             /* 0x148 */
	uint32_t sm_ip_bm_free_next_offset;       /* 0x14c */
	uint32_t sm_version;                      /* 0x150 */
	uint32_t sm_struct_size;                  /* 0x154 */
	spaceman_datazone_info_phys_t sm_datazone;/* 0x158 */
} spaceman_phys_t;

#define SM_FLAG_VERSIONED 0x00000001
#define CI_COUNT_MASK 0x000FFFFF
#define CI_COUNT_RESERVED_MASK 0xFFF00000
#define SPACEMAN_IP_BM_TX_MULTIPLIER 16
#define SPACEMAN_IP_BM_INDEX_INVALID 0xFFFF
#define SPACEMAN_IP_BM_BLOCK_COUNT_MAX 0xFFFE

/* Reaper */

typedef struct {
	obj_phys_t nr_o;
	uint64_t nr_next_reap_id;
	uint64_t nr_completed_id;
	oid_t nr_head;
	oid_t nr_tail;
	uint32_t nr_flags;
	uint32_t nr_rlcount;
	uint32_t nr_type;
	uint32_t nr_size;
	oid_t nr_fs_oid;
	oid_t nr_oid;
	xid_t nr_xid;
	uint32_t nr_nrle_flags;
	uint32_t nr_state_buffer_size;
	uint8_t nr_state_buffer[];
} nx_reaper_phys_t;

typedef struct {
	uint32_t nrle_next;
	uint32_t nrle_flags;
	uint32_t nrle_type;
	uint32_t nrle_size;
	oid_t nrle_fs_oid;
	oid_t nrle_oid;
	xid_t nrle_xid;
} nx_reap_list_entry_t;

typedef struct {
	obj_phys_t nrl_o;
	oid_t nrl_next;
	uint32_t nrl_flags;
	uint32_t nrl_max;
	uint32_t nrl_count;
	uint32_t nrl_first;
	uint32_t nrl_last;
	uint32_t nrl_free;
	nx_reap_list_entry_t nrl_entries[];
} nx_reap_list_phys_t;

#define NR_BHM_FLAG 0x00000001
#define NR_CONTINUE 0x00000002

/* Compression (decmpfs) */

#define DECMPFS_MAGIC 0x636d7066 /* 'fpmc' read little-endian */

typedef struct {
	uint32_t compression_magic;
	uint32_t compression_type;
	uint64_t uncompressed_size;
	uint8_t attr_bytes[];
} decmpfs_disk_header_t;

enum {
	DECMPFS_TYPE_ZLIB_XATTR = 3,
	DECMPFS_TYPE_ZLIB_RSRC = 4,
	DECMPFS_TYPE_DATALESS = 5,
	DECMPFS_TYPE_LZVN_XATTR = 7,
	DECMPFS_TYPE_LZVN_RSRC = 8,
	DECMPFS_TYPE_PLAIN_XATTR = 9,
	DECMPFS_TYPE_PLAIN_RSRC = 10,
	DECMPFS_TYPE_LZFSE_XATTR = 11,
	DECMPFS_TYPE_LZFSE_RSRC = 12,
	DECMPFS_TYPE_LZBITMAP_XATTR = 13,
	DECMPFS_TYPE_LZBITMAP_RSRC = 14
};

#define DECMPFS_BLOCK_SIZE 0x10000

/* Version 1 layouts that differ from version 2 */

/* File-system keys: object identifier, then a type byte and a kind byte */
#define APFS_V1_KEY_HDR_SIZE 10

/* Inode values: the extended fields start at 0x68 instead of 0x5c */
#define APFS_V1_INODE_FIXED_SIZE 0x68
#define APFS_V1_INODE_NLINK 0x30
#define APFS_V1_INODE_INTERNAL_FLAGS 0x38
#define APFS_V1_INODE_PROT_CLASS 0x40
#define APFS_V1_INODE_WRITE_GEN 0x44
#define APFS_V1_INODE_BSD_FLAGS 0x48
#define APFS_V1_INODE_UID 0x50
#define APFS_V1_INODE_GID 0x54
#define APFS_V1_INODE_MODE 0x58
#define APFS_V1_INODE_PAD1 0x5a
#define APFS_V1_INODE_UNCOMPRESSED_SIZE 0x60

/* Extended attribute values: 32-bit flags, then the 16-bit length */
#define APFS_V1_XATTR_HDR_SIZE 6

/* Volume superblocks lack version 2's reserve count and end before the role */
#define APFS_V1_VSB_SHIFT_START 0x48
#define APFS_V1_VSB_SHIFT 8
#define APFS_V1_VSB_END 0x3bc

#define APFS_V1_NX_TEST_TYPE 0x80
#define APFS_V1_NX_MAX_FILE_SYSTEMS 6

#define APFS_V1_FSTREE_FLAGS BTREE_ALLOW_GHOSTS
#define APFS_V1_EXTREF_FLAGS (BTREE_ALLOW_GHOSTS | BTREE_PHYSICAL)
#define APFS_V1_SNAPMETA_FLAGS BTREE_PHYSICAL
#define APFS_V1_OMAP_TREE_FLAGS BTREE_PHYSICAL

/* Space manager */
typedef struct {
	uint64_t count;
	oid_t tree_oid;
	xid_t oldest_xid;
} apfs_v1_free_queue_t;

typedef struct {
	obj_phys_t sm_o;                          /* 0x000 */
	uint32_t sm_unknown_20;                   /* 0x020 */
	uint32_t sm_block_size;                   /* 0x024 */
	uint64_t sm_block_count;                  /* 0x028 */
	uint64_t sm_chunk_count;                  /* 0x030 */
	uint32_t sm_cib_count;                    /* 0x038 */
	uint32_t sm_cab_count;                    /* 0x03c */
	uint32_t sm_blocks_per_chunk;             /* 0x040 */
	uint32_t sm_chunks_per_cib;               /* 0x044 */
	uint32_t sm_cibs_per_cab;                 /* 0x048 */
	uint32_t sm_ip_bm_tx_multiplier;          /* 0x04c */
	uint64_t sm_ip_block_count;               /* 0x050 */
	uint32_t sm_ip_bm_size_in_blocks;         /* 0x058 */
	uint32_t sm_ip_bm_block_count;            /* 0x05c */
	paddr_t sm_ip_bm_base;                    /* 0x060 */
	paddr_t sm_ip_base;                       /* 0x068 */
	uint64_t sm_fs_reserve_block_count;       /* 0x070 */
	uint64_t sm_fs_reserve_alloc_count;       /* 0x078 */
	uint64_t sm_free_count;                   /* 0x080 */
	apfs_v1_free_queue_t sm_fq[2];            /* 0x088 */
	uint16_t sm_unknown_b8;                   /* 0x0b8 */
	uint16_t sm_unknown_ba;                   /* 0x0ba */
	uint16_t sm_ip_bm_free_head;              /* 0x0bc */
	uint16_t sm_ip_bm_free_tail;              /* 0x0be */
	xid_t sm_ip_bm_xid;                       /* 0x0c0 */
	uint16_t sm_ip_bm_index;                  /* 0x0c8 */
	uint16_t sm_pad[3];                       /* 0x0ca */
	uint16_t sm_ip_bm_free_next[16];          /* 0x0d0 */
	paddr_t sm_addr[];                        /* 0x0f0: CIB (or CAB) addresses */
} apfs_v1_spaceman_phys_t;

#define APFS_V1_SM_IP_BM_RING 16

/* Partition type UUID for APFS in GPT (7C3457EF-0000-11AA-AA11-00306543ECAC) */
#define APFS_GPT_PARTITION_UUID "7C3457EF-0000-11AA-AA11-00306543ECAC"

#pragma pack(pop)

/* Layout checks (C99 has no static assertions): a compiler that lays these
 * structures out differently fails to build here */
#define APFS_LAYOUT(t, n) typedef char apfs_layout_##t[sizeof(t) == (n) ? 1 : -1]
APFS_LAYOUT(obj_phys_t, 32);
APFS_LAYOUT(nx_superblock_t, 1408);
APFS_LAYOUT(apfs_superblock_t, 1108);
APFS_LAYOUT(btree_node_phys_t, 56);
APFS_LAYOUT(btree_info_t, 40);
APFS_LAYOUT(omap_phys_t, 88);
APFS_LAYOUT(j_dstream_t, 40);
APFS_LAYOUT(spaceman_phys_t, 2520);
APFS_LAYOUT(chunk_info_t, 32);
APFS_LAYOUT(checkpoint_mapping_t, 40);
APFS_LAYOUT(integrity_meta_phys_t, 128);
APFS_LAYOUT(j_snap_metadata_val_t, 50);
APFS_LAYOUT(apfs_v1_spaceman_phys_t, 0xf0);

#endif
