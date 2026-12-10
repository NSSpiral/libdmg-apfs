/*
 * v1.c
 * apfs-tool
 *
 * Converts version 1 on-disk objects to and from the version 2 layouts used
 * in memory.
 */

#include <stdlib.h>
#include <string.h>

#include "apfs/apfs.h"

#define ALIGN8(x) (((x) + 7U) & ~7U)

#define SM_V2_STRUCT_SIZE 0x9d8
#define SM_V2_XID_OFF SM_V2_STRUCT_SIZE
#define SM_V2_BMOFF_OFF (SM_V2_XID_OFF + 8)
#define SM_V2_FREE_NEXT_OFF (SM_V2_BMOFF_OFF + 8)
#define SM_V2_ADDR_OFF (SM_V2_FREE_NEXT_OFF + 2 * APFS_V1_SM_IP_BM_RING)

/* Records */

static int rec_type(const uint8_t* k, uint16_t klen) {
	return klen >= 8 ? (int)(apfs_get64(k) >> OBJ_TYPE_SHIFT) : -1;
}

static int16_t value_delta(const apfs_btree_t* bt, int type, int leaf) {
	if(!leaf || bt->subtype != OBJECT_TYPE_FSTREE)
		return 0;
	if(type == APFS_TYPE_INODE)
		return APFS_V1_INODE_FIXED_SIZE - 0x5c;
	if(type == APFS_TYPE_XATTR)
		return APFS_V1_XATTR_HDR_SIZE - 4;
	return 0;
}

void apfs_v1_rec_lens(const apfs_btree_t* bt, const uint8_t* k, uint16_t klen, uint16_t vlen, int leaf,
		uint16_t* klen_out, uint16_t* vlen_out) {
	*klen_out = (uint16_t)(klen + APFS_V1_KEY_HDR_SIZE - 8);
	*vlen_out = vlen == 0xffff ? vlen : (uint16_t)(vlen + value_delta(bt, rec_type(k, klen), leaf));
}

uint32_t apfs_v1_rec_disk_size(const apfs_btree_t* bt, const uint8_t* k, uint16_t klen, uint16_t vlen, int leaf) {
	uint16_t ekl, evl;
	apfs_v1_rec_lens(bt, k, klen, vlen, leaf, &ekl, &evl);
	return ALIGN8(ekl) + (evl == 0xffff ? 0 : ALIGN8(evl));
}

int apfs_v1_rec_decode(const apfs_btree_t* bt, int leaf, const uint8_t* k, uint16_t klen, const uint8_t* v, uint16_t vlen,
		uint8_t* kout, uint16_t* klen_out, uint8_t* vout, uint16_t* vlen_out) {
	uint64_t oid;
	uint8_t type, kind;

	if(klen < APFS_V1_KEY_HDR_SIZE)
		return APFS_ECORRUPT;
	oid = apfs_get64(k);
	type = k[8];
	kind = k[9];
	if(oid & ~OBJ_ID_MASK || type > 0xf)
		return APFS_ECORRUPT;
	apfs_put64(kout, oid | ((uint64_t)type << OBJ_TYPE_SHIFT));
	memcpy(kout + 8, k + APFS_V1_KEY_HDR_SIZE, klen - APFS_V1_KEY_HDR_SIZE);
	*klen_out = (uint16_t)(klen - 2);

	if(vlen == 0xffff || !leaf) {
		if(vlen != 0xffff)
			memcpy(vout, v, vlen);
		*vlen_out = vlen;
		return APFS_OK;
	}

	if(bt->subtype == OBJECT_TYPE_FSTREE && type == APFS_TYPE_INODE) {
		const uint8_t* s = v;
		uint8_t* d = vout;
		if(vlen < APFS_V1_INODE_FIXED_SIZE)
			return APFS_ECORRUPT;
		memcpy(d, s, 0x30);
		apfs_put64(d + 0x30, apfs_get64(s + APFS_V1_INODE_INTERNAL_FLAGS));
		apfs_put32(d + 0x38, apfs_get32(s + APFS_V1_INODE_NLINK));
		apfs_put32(d + 0x3c, apfs_get32(s + APFS_V1_INODE_PROT_CLASS));
		apfs_put32(d + 0x40, apfs_get32(s + APFS_V1_INODE_WRITE_GEN));
		apfs_put32(d + 0x44, apfs_get32(s + APFS_V1_INODE_BSD_FLAGS));
		apfs_put32(d + 0x48, apfs_get32(s + APFS_V1_INODE_UID));
		apfs_put32(d + 0x4c, apfs_get32(s + APFS_V1_INODE_GID));
		apfs_put16(d + 0x50, apfs_get16(s + APFS_V1_INODE_MODE));
		apfs_put16(d + 0x52, apfs_get16(s + APFS_V1_INODE_PAD1));
		apfs_put64(d + 0x54, apfs_get64(s + APFS_V1_INODE_UNCOMPRESSED_SIZE));
		memcpy(d + 0x5c, s + APFS_V1_INODE_FIXED_SIZE, vlen - APFS_V1_INODE_FIXED_SIZE);
		*vlen_out = (uint16_t)(vlen - (APFS_V1_INODE_FIXED_SIZE - 0x5c));
		return APFS_OK;
	}
	if(bt->subtype == OBJECT_TYPE_FSTREE && type == APFS_TYPE_XATTR) {
		if(vlen < APFS_V1_XATTR_HDR_SIZE)
			return APFS_ECORRUPT;
		apfs_put16(vout, (uint16_t)apfs_get32(v));
		memcpy(vout + 2, v + 4, vlen - 4);
		*vlen_out = (uint16_t)(vlen - 2);
		return APFS_OK;
	}
	memcpy(vout, v, vlen);
	*vlen_out = vlen;
	/* extent references keep their kind in the key */
	if(bt->subtype == OBJECT_TYPE_BLOCKREFTREE && type == APFS_TYPE_EXTENT && vlen >= 8)
		apfs_put64(vout, (apfs_get64(v) & PEXT_LEN_MASK) | ((uint64_t)(kind & 0xf) << PEXT_KIND_SHIFT));
	return APFS_OK;
}

int apfs_v1_rec_encode(const apfs_btree_t* bt, int leaf, const uint8_t* k, uint16_t klen, const uint8_t* v, uint16_t vlen,
		uint8_t* kout, uint16_t* klen_out, uint8_t* vout, uint16_t* vlen_out) {
	uint64_t hdr;
	uint8_t type, kind = APFS_KIND_NEW;

	if(klen < 8)
		return APFS_EINVAL;
	hdr = apfs_get64(k);
	type = (uint8_t)(hdr >> OBJ_TYPE_SHIFT);

	if(vlen == 0xffff || !leaf) {
		if(vlen != 0xffff)
			memcpy(vout, v, vlen);
		*vlen_out = vlen;
	} else if(bt->subtype == OBJECT_TYPE_FSTREE && type == APFS_TYPE_INODE) {
		const uint8_t* s = v;
		uint8_t* d = vout;
		if(vlen < 0x5c)
			return APFS_EINVAL;
		memset(d, 0, APFS_V1_INODE_FIXED_SIZE);
		memcpy(d, s, 0x30);
		apfs_put64(d + APFS_V1_INODE_INTERNAL_FLAGS, apfs_get64(s + 0x30));
		apfs_put32(d + APFS_V1_INODE_NLINK, apfs_get32(s + 0x38));
		apfs_put32(d + APFS_V1_INODE_PROT_CLASS, apfs_get32(s + 0x3c));
		apfs_put32(d + APFS_V1_INODE_WRITE_GEN, apfs_get32(s + 0x40));
		apfs_put32(d + APFS_V1_INODE_BSD_FLAGS, apfs_get32(s + 0x44));
		apfs_put32(d + APFS_V1_INODE_UID, apfs_get32(s + 0x48));
		apfs_put32(d + APFS_V1_INODE_GID, apfs_get32(s + 0x4c));
		apfs_put16(d + APFS_V1_INODE_MODE, apfs_get16(s + 0x50));
		apfs_put16(d + APFS_V1_INODE_PAD1, apfs_get16(s + 0x52));
		apfs_put64(d + APFS_V1_INODE_UNCOMPRESSED_SIZE, apfs_get64(s + 0x54));
		memcpy(d + APFS_V1_INODE_FIXED_SIZE, s + 0x5c, vlen - 0x5c);
		*vlen_out = (uint16_t)(vlen + (APFS_V1_INODE_FIXED_SIZE - 0x5c));
	} else if(bt->subtype == OBJECT_TYPE_FSTREE && type == APFS_TYPE_XATTR) {
		if(vlen < 4)
			return APFS_EINVAL;
		apfs_put32(vout, apfs_get16(v));
		memcpy(vout + 4, v + 2, vlen - 2);
		*vlen_out = (uint16_t)(vlen + 2);
	} else {
		memcpy(vout, v, vlen);
		*vlen_out = vlen;
		if(bt->subtype == OBJECT_TYPE_BLOCKREFTREE && type == APFS_TYPE_EXTENT && vlen >= 8) {
			uint8_t pk = (uint8_t)(apfs_get64(v) >> PEXT_KIND_SHIFT);
			if(pk)
				kind = pk;
			apfs_put64(vout, apfs_get64(v) & PEXT_LEN_MASK);
		}
	}

	apfs_put64(kout, hdr & OBJ_ID_MASK);
	kout[8] = type;
	kout[9] = kind;
	memcpy(kout + APFS_V1_KEY_HDR_SIZE, k + 8, klen - 8);
	*klen_out = (uint16_t)(klen + 2);
	return APFS_OK;
}

/* Volume superblocks */

void apfs_v1_vsb_decode(const uint8_t* disk, uint8_t* sb, uint32_t bs) {
	memset(sb, 0, bs);
	memcpy(sb, disk, APFS_V1_VSB_SHIFT_START);
	memcpy(sb + APFS_V1_VSB_SHIFT_START + APFS_V1_VSB_SHIFT, disk + APFS_V1_VSB_SHIFT_START,
			APFS_V1_VSB_END - APFS_V1_VSB_SHIFT_START);
}

void apfs_v1_vsb_encode(const uint8_t* sb, uint8_t* disk, uint32_t bs) {
	memset(disk, 0, bs);
	memcpy(disk, sb, APFS_V1_VSB_SHIFT_START);
	memcpy(disk + APFS_V1_VSB_SHIFT_START, sb + APFS_V1_VSB_SHIFT_START + APFS_V1_VSB_SHIFT,
			APFS_V1_VSB_END - APFS_V1_VSB_SHIFT_START);
}

int apfs_vsb_read(apfs_nx_t* nx, paddr_t paddr, uint8_t* buf, uint32_t* type, xid_t* xid) {
	uint8_t* disk;
	int ret;
	if(nx->version != 1)
		return apfs_read_obj(nx, paddr, buf, type, NULL, NULL, xid);
	disk = (uint8_t*)apfs_malloc(nx->bs);
	ret = apfs_read_obj(nx, paddr, disk, type, NULL, NULL, xid);
	if(ret == APFS_OK)
		apfs_v1_vsb_decode(disk, buf, nx->bs);
	free(disk);
	return ret;
}

int apfs_vsb_write(apfs_nx_t* nx, paddr_t paddr, const uint8_t* sb) {
	uint8_t* disk = (uint8_t*)apfs_malloc(nx->bs);
	int ret;
	if(nx->version == 1)
		apfs_v1_vsb_encode(sb, disk, nx->bs);
	else
		memcpy(disk, sb, nx->bs);
	ret = apfs_write_obj(nx, paddr, disk);
	free(disk);
	return ret;
}

/* Space manager */

int apfs_v1_sm_decode(const uint8_t* disk, uint8_t* out, uint32_t size) {
	const apfs_v1_spaceman_phys_t* s = (const apfs_v1_spaceman_phys_t*)disk;
	spaceman_phys_t* d = (spaceman_phys_t*)out;
	uint32_t naddr = LE32(s->sm_cab_count) ? LE32(s->sm_cab_count) : LE32(s->sm_cib_count);
	uint32_t i;

	if(LE32(s->sm_ip_bm_size_in_blocks) != 1 || LE32(s->sm_ip_bm_block_count) != APFS_V1_SM_IP_BM_RING) {
		APFS_ERR("unsupported version 1 space manager layout");
		return APFS_EUNSUPP;
	}
	if(sizeof(apfs_v1_spaceman_phys_t) + 8 * naddr > size || SM_V2_ADDR_OFF + 8 * naddr > size)
		return APFS_ECORRUPT;

	memset(out, 0, size);
	memcpy(out, disk, sizeof(obj_phys_t));
	d->sm_block_size = s->sm_block_size;
	d->sm_blocks_per_chunk = s->sm_blocks_per_chunk;
	d->sm_chunks_per_cib = s->sm_chunks_per_cib;
	d->sm_cibs_per_cab = s->sm_cibs_per_cab;
	d->sm_dev[SD_MAIN].sm_block_count = s->sm_block_count;
	d->sm_dev[SD_MAIN].sm_chunk_count = s->sm_chunk_count;
	d->sm_dev[SD_MAIN].sm_cib_count = s->sm_cib_count;
	d->sm_dev[SD_MAIN].sm_cab_count = s->sm_cab_count;
	d->sm_dev[SD_MAIN].sm_free_count = s->sm_free_count;
	d->sm_dev[SD_MAIN].sm_addr_offset = LE32(SM_V2_ADDR_OFF);
	d->sm_dev[SD_TIER2].sm_addr_offset = LE32(SM_V2_ADDR_OFF + 8 * naddr);
	d->sm_ip_bm_tx_multiplier = s->sm_ip_bm_tx_multiplier;
	d->sm_ip_block_count = s->sm_ip_block_count;
	d->sm_ip_bm_size_in_blocks = s->sm_ip_bm_size_in_blocks;
	d->sm_ip_bm_block_count = s->sm_ip_bm_block_count;
	d->sm_ip_bm_base = s->sm_ip_bm_base;
	d->sm_ip_base = s->sm_ip_base;
	d->sm_fs_reserve_block_count = s->sm_fs_reserve_block_count;
	d->sm_fs_reserve_alloc_count = s->sm_fs_reserve_alloc_count;
	for(i = 0; i < 2; i++) {
		d->sm_fq[i].sfq_count = s->sm_fq[i].count;
		d->sm_fq[i].sfq_tree_oid = s->sm_fq[i].tree_oid;
		d->sm_fq[i].sfq_oldest_xid = s->sm_fq[i].oldest_xid;
	}
	d->sm_ip_bm_free_head = s->sm_ip_bm_free_head;
	d->sm_ip_bm_free_tail = s->sm_ip_bm_free_tail;
	d->sm_ip_bm_xid_offset = LE32(SM_V2_XID_OFF);
	d->sm_ip_bitmap_offset = LE32(SM_V2_BMOFF_OFF);
	d->sm_ip_bm_free_next_offset = LE32(SM_V2_FREE_NEXT_OFF);
	d->sm_struct_size = LE32(SM_V2_STRUCT_SIZE);
	memcpy(out + SM_V2_XID_OFF, &s->sm_ip_bm_xid, 8);
	memcpy(out + SM_V2_BMOFF_OFF, &s->sm_ip_bm_index, 2);
	memcpy(out + SM_V2_FREE_NEXT_OFF, s->sm_ip_bm_free_next, sizeof(s->sm_ip_bm_free_next));
	memcpy(out + SM_V2_ADDR_OFF, s->sm_addr, 8 * naddr);
	return APFS_OK;
}

int apfs_v1_sm_encode(const uint8_t* in, uint8_t* disk, uint32_t size) {
	const spaceman_phys_t* s = (const spaceman_phys_t*)in;
	apfs_v1_spaceman_phys_t* d = (apfs_v1_spaceman_phys_t*)disk;
	uint32_t naddr = LE32(s->sm_dev[SD_MAIN].sm_cab_count) ? LE32(s->sm_dev[SD_MAIN].sm_cab_count) : LE32(s->sm_dev[SD_MAIN].sm_cib_count);
	uint32_t xoff = LE32(s->sm_ip_bm_xid_offset), boff = LE32(s->sm_ip_bitmap_offset);
	uint32_t foff = LE32(s->sm_ip_bm_free_next_offset), aoff = LE32(s->sm_dev[SD_MAIN].sm_addr_offset);
	uint32_t i;

	if(LE32(s->sm_ip_bm_size_in_blocks) != 1 || LE32(s->sm_ip_bm_block_count) != APFS_V1_SM_IP_BM_RING ||
			LE64(s->sm_dev[SD_TIER2].sm_block_count)) {
		APFS_ERR("this space manager cannot be stored in a version 1 container");
		return APFS_EUNSUPP;
	}
	if(sizeof(apfs_v1_spaceman_phys_t) + 8 * naddr > size || xoff + 8 > size || boff + 2 > size ||
			foff + 2 * APFS_V1_SM_IP_BM_RING > size || aoff + 8 * naddr > size)
		return APFS_ERANGE;

	memcpy(disk, in, sizeof(obj_phys_t));
	d->sm_block_size = s->sm_block_size;
	d->sm_block_count = s->sm_dev[SD_MAIN].sm_block_count;
	d->sm_chunk_count = s->sm_dev[SD_MAIN].sm_chunk_count;
	d->sm_cib_count = s->sm_dev[SD_MAIN].sm_cib_count;
	d->sm_cab_count = s->sm_dev[SD_MAIN].sm_cab_count;
	d->sm_blocks_per_chunk = s->sm_blocks_per_chunk;
	d->sm_chunks_per_cib = s->sm_chunks_per_cib;
	d->sm_cibs_per_cab = s->sm_cibs_per_cab;
	d->sm_ip_bm_tx_multiplier = s->sm_ip_bm_tx_multiplier;
	d->sm_ip_block_count = s->sm_ip_block_count;
	d->sm_ip_bm_size_in_blocks = s->sm_ip_bm_size_in_blocks;
	d->sm_ip_bm_block_count = s->sm_ip_bm_block_count;
	d->sm_ip_bm_base = s->sm_ip_bm_base;
	d->sm_ip_base = s->sm_ip_base;
	d->sm_fs_reserve_block_count = s->sm_fs_reserve_block_count;
	d->sm_fs_reserve_alloc_count = s->sm_fs_reserve_alloc_count;
	d->sm_free_count = s->sm_dev[SD_MAIN].sm_free_count;
	for(i = 0; i < 2; i++) {
		d->sm_fq[i].count = s->sm_fq[i].sfq_count;
		d->sm_fq[i].tree_oid = s->sm_fq[i].sfq_tree_oid;
		d->sm_fq[i].oldest_xid = s->sm_fq[i].sfq_oldest_xid;
	}
	d->sm_ip_bm_free_head = s->sm_ip_bm_free_head;
	d->sm_ip_bm_free_tail = s->sm_ip_bm_free_tail;
	memcpy(&d->sm_ip_bm_xid, in + xoff, 8);
	memcpy(&d->sm_ip_bm_index, in + boff, 2);
	memcpy(d->sm_ip_bm_free_next, in + foff, sizeof(d->sm_ip_bm_free_next));
	memcpy(d->sm_addr, in + aoff, 8 * naddr);
	return APFS_OK;
}

/* A space manager template for a new version 1 container */
void apfs_v1_sm_template(uint8_t* disk, uint32_t size) {
	apfs_v1_spaceman_phys_t* d = (apfs_v1_spaceman_phys_t*)disk;
	memset(disk, 0, size);
	d->sm_unknown_b8 = LE16(1);
	d->sm_unknown_ba = LE16(0x200);
}

void apfs_v1_nx_block0(uint8_t* sb) {
	nx_superblock_t* s = (nx_superblock_t*)sb;
	s->nx_xp_desc_index = 0;
	s->nx_xp_desc_len = 0;
	s->nx_xp_data_index = 0;
	s->nx_xp_data_len = 0;
}
