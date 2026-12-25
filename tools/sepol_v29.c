/*
 * Downgrade Android 7.1 (version 30, AVTAB_XPERMS) binary sepolicy to
 * version 29 for Samsung/Spreadtrum Linux 3.10.65 kernels that implement
 * the Marshmallow AVTAB_OPNUM version-30 ABI.
 *
 * Usage: sepol_v29 <input_sepolicy> <output_sepolicy> [--permissive]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sepol/policydb/policydb.h>
#include <sepol/policydb/avtab.h>
#include <sepol/policydb/ebitmap.h>

static int strip_xperms(avtab_t *a) {
    int removed = 0;
    for (uint32_t i = 0; i < a->nslot; i++) {
        avtab_ptr_t prev = NULL, cur = a->htable[i];
        while (cur) {
            avtab_ptr_t next = cur->next;
            if (cur->key.specified & AVTAB_XPERMS) {
                if (prev) prev->next = next;
                else a->htable[i] = next;
                free(cur->datum.xperms);
                free(cur);
                a->nel--;
                removed++;
            } else {
                prev = cur;
            }
            cur = next;
        }
    }
    return removed;
}

int main(int argc, char **argv) {
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: %s <in_sepolicy> <out_sepolicy> [--permissive]\n", argv[0]);
        return 1;
    }
    int make_permissive = (argc == 4 && strcmp(argv[3], "--permissive") == 0);

    FILE *fp = fopen(argv[1], "rb");
    if (!fp) {
        perror("fopen input");
        return 1;
    }
    policydb_t p;
    policy_file_t pf;
    policydb_init(&p);
    policy_file_init(&pf);
    pf.type = PF_USE_STDIO;
    pf.fp = fp;
    if (policydb_read(&p, &pf, 0) < 0) {
        fprintf(stderr, "sepol_v29: policydb_read failed on %s\n", argv[1]);
        fclose(fp);
        return 1;
    }
    fclose(fp);

    int r1 = strip_xperms(&p.te_avtab);
    int r2 = strip_xperms(&p.te_cond_avtab);
    int marked = 0;
    if (make_permissive) {
        for (uint32_t t = 1; t <= p.p_types.nprim; t++) {
            type_datum_t *td = p.type_val_to_struct[t - 1];
            if (td && td->flavor == TYPE_TYPE) {
                if (ebitmap_set_bit(&p.permissive_map, t, 1) == 0) marked++;
            }
        }
    }

    p.policyvers = 29;
    void *data = NULL;
    size_t len = 0;
    if (policydb_to_image(NULL, &p, &data, &len) < 0) {
        fprintf(stderr, "sepol_v29: policydb_to_image failed\n");
        return 1;
    }

    FILE *out = fopen(argv[2], "wb");
    if (!out || fwrite(data, 1, len, out) != len) {
        perror("write output");
        if (out) fclose(out);
        free(data);
        return 1;
    }
    fclose(out);
    free(data);

    printf("sepol_v29: %s -> %s (%zu bytes, ver=29, stripped_xperms=%d+%d, permissive_types=%d)\n",
           argv[1], argv[2], len, r1, r2, marked);
    return 0;
}
