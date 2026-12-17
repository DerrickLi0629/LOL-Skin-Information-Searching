#ifndef ATLAS_MODEL_H
#define ATLAS_MODEL_H
#include <wchar.h>

/* All strings have library lifetime. A series is keyed by its localized,
   folded name. Distinct client IDs may have the same display name. */
typedef struct { const wchar_t *name,*key,*query; } SkinLine;
typedef struct {
 const wchar_t *priceBasis,*dateBasis,*pending,*overseas,*shopDate,*until,*priceSource;
 const SkinLine *lines[2];
} SkinReview;
typedef struct {
 const wchar_t *id,*name,*hero,*quality,*price,*date,*access,*limited,*note;
 const wchar_t *search,*detail,*source;
 const wchar_t **cells;
 SkinReview review;
} Skin;
#endif
