#ifndef V2M_JSON_H
#define V2M_JSON_H

typedef enum {
    JSON_NULL, JSON_BOOL, JSON_NUM, JSON_STR, JSON_ARR, JSON_OBJ
} JsonType;

typedef struct JsonNode JsonNode;
struct JsonNode {
    JsonType    type;
    const char *key;
    const char *sval;
    double      nval;
    int         bval;
    JsonNode   *child;
    JsonNode   *next;
};

JsonNode *json_parse(char *text, JsonNode *pool, int pool_size);
JsonNode *json_obj_get(const JsonNode *obj, const char *key);
double      json_num(const JsonNode *obj, const char *key, double def);
int         json_bool(const JsonNode *obj, const char *key, int def);
const char *json_str(const JsonNode *obj, const char *key, const char *def);

#endif /* V2M_JSON_H */
