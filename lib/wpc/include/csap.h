/* Wirepas Oy licensed under Apache License, Version 2.0
 *
 * See file LICENSE for full license details.
 *
 */
#ifndef CSAP_H_
#define CSAP_H_

#include <stdint.h>
#include "wpc_constants.h"
#include "attribute.h"

/* Attributes ID */
#define C_NODE_ADDRESS_ID 1
#define C_NETWORK_ADDRESS_ID 2
#define C_NETWORK_CHANNEL_ID 3
#define C_NODE_ROLE_ID 4
#define C_MTU_ID 5
#define C_PDU_BUFFER_SIZE_ID 6
#define C_SCRATCHPAD_SEQUENCE_ID 7
#define C_MESH_API_VER_ID 8
#define C_FIRMWARE_MAJOR_ID 9
#define C_FIRMWARE_MINOR_ID 10
#define C_FIRMWARE_MAINT_ID 11
#define C_FIRMWARE_DEV_ID 12
#define C_CIPHER_KEY_ID 13
#define C_AUTH_KEY_ID 14
#define C_CHANNEL_LIM_ID 15
#define C_APP_CONFIG_DATA_SIZE_ID 16
#define C_HW_MAGIC 17
#define C_STACK_PROFILE 18
#define C_OFFLINE_SCAN 20
#define C_CHANNEL_MAP 21
#define C_FEATURE_LOCK_BITS 22
#define C_FEATURE_LOCK_KEY 23
#define C_RESERVED_CHANNELS 25
#define C_NETWORK_KEY_PAIR_ID 26
#define C_MANAGEMENT_KEY_PAIR_ID 27
#define C_PROVISIONING_CONFIG_ID 28

/* Provisioning configuration UID maximum length (the wire structs below).
 * Must match WPC_PROVISIONING_UID_MAX_LEN (api/wpc.h, the host-API types);
 * wpc.c static-asserts the two agree. */
#define C_PROVISIONING_UID_MAX_LEN 79

/* Provisioning configuration attribute VALUE layout, as written to the
 * node (attribute C_PROVISIONING_CONFIG_ID): fixed fields followed by the
 * variable-length UID (uid_len valid bytes of uid[]). */
typedef struct __attribute__((__packed__))
{
    uint8_t method;
    uint8_t retries;
    uint16_t timeout_s;
    uint8_t encryption_key[16];
    uint8_t authentication_key[16];
    uint8_t uid_len;
    uint8_t uid[C_PROVISIONING_UID_MAX_LEN];
} provisioning_config_req_pl_t;

/* Provisioning configuration attribute VALUE layout, as read back from
 * the node. The keys themselves are not readable: only a CRC16 over them. */
typedef struct __attribute__((__packed__))
{
    uint8_t method;
    uint8_t retries;
    uint16_t timeout_s;
    uint16_t key_crc16;
    uint8_t uid_len;
    uint8_t uid[C_PROVISIONING_UID_MAX_LEN];
} provisioning_config_resp_pl_t;


typedef struct __attribute__((__packed__))
{
    uint32_t reset_key;
} csap_factory_reset_req_pl_t;

/**
 * \brief    Request to write a configuration attribute to the stack
 * \param    attribute_id
 *           The attribute id to write
 * \param    attribute length
 *           The attribute length
 * \param    attribute_value_p
 *           Pointer to the attribute value
 * \return   negative value if the request fails,
 *           a Mesh positive result otherwise
 */
static inline int csap_attribute_write_request(uint16_t attribute_id,
                                               uint8_t attribute_length,
                                               const uint8_t * attribute_value_p)
{
    return attribute_write_request(CSAP_ATTRIBUTE_WRITE_REQUEST, attribute_id, attribute_length, attribute_value_p);
}

/**
 * \brief    Request to read a configuration attribute from the stack
 * \param    attribute_id
 *           The attribute id to read
 * \param    attribute length
 *           The attribute length
 * \param    attribute_value_p
 *           Pointer to store the attribute value
 * \return   negative value if the request fails,
 *           a Mesh positive result otherwise
 */
static inline int csap_attribute_read_request(uint16_t attribute_id,
                                              uint8_t attribute_length,
                                              uint8_t * attribute_value_p)
{
    return attribute_read_request(CSAP_ATTRIBUTE_READ_REQUEST, attribute_id, attribute_length, attribute_value_p);
}

/**
 * \brief    Request to read a variable-length configuration attribute
 *           from the stack
 * \param    attribute_id
 *           The attribute id to read
 * \param    max_length
 *           The size of the buffer pointed by attribute_value_p
 * \param    attribute_length_p
 *           Pointer to store the confirmed attribute length. Set to 0
 *           unless the result is 0 (success)
 * \param    attribute_value_p
 *           Pointer to store the attribute value
 * \return   negative value if the request fails or if the confirmed
 *           attribute does not fit in max_length bytes,
 *           the attribute read result code (0 = success) otherwise.
 *           The value is only copied when it fits the caller's buffer.
 */
static inline int csap_attribute_read_request_vlen(uint16_t attribute_id,
                                                   uint8_t max_length,
                                                   uint8_t * attribute_length_p,
                                                   uint8_t * attribute_value_p)
{
    return attribute_read_request_vlen(CSAP_ATTRIBUTE_READ_REQUEST,
                                       attribute_id,
                                       max_length,
                                       attribute_length_p,
                                       attribute_value_p);
}

/**
 * \brief    Clear all persistent attributes
 * \return   negative value if the request fails,
 *           a Mesh positive result otherwise
 */
int csap_factory_reset_request();

#endif /* CSAP_H_ */
