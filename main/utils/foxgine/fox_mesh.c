#include "fox_mesh.h"
#include "fox_draw.h"

#define FLT_MAX 3.402823466e+38F
#define FLT_MIN -3.402823466e+38F

Vec3f computeNormal(Vec3f tri[3]) {
    Vec3f edge1, edge2;
    edge1.x = tri[1].x - tri[0].x;
    edge1.y = tri[1].y - tri[0].y;
    edge1.z = tri[1].z - tri[0].z;

    edge2.x = tri[2].x - tri[0].x;
    edge2.y = tri[2].y - tri[0].y;
    edge2.z = tri[2].z - tri[0].z;
    
    Vec3f normal;
    normal.x = edge1.y * edge2.z - edge1.z * edge2.y;
    normal.y = edge1.z * edge2.x - edge1.x * edge2.z;
    normal.z = edge1.x * edge2.y - edge1.y * edge2.x;
    
    float len = fastsqrt(normal.x*normal.x + normal.y*normal.y + normal.z*normal.z);
    if (len != 0.0f) {
        normal.x /= len;
        normal.y /= len;
        normal.z /= len;
    }

    return normal;
}

void computeMeshBounds(Mesh *mesh) {
    AABB bounds = {
        .min = { FLT_MAX, FLT_MAX, FLT_MAX },
        .max = { -FLT_MAX, -FLT_MAX, -FLT_MAX }
    };

    for (uint32_t i = 0; i < mesh->vertCount; i++) {
        Vec3f v = mesh->verts[i];
        if (v.x < bounds.min.x) bounds.min.x = v.x;
        if (v.y < bounds.min.y) bounds.min.y = v.y;
        if (v.z < bounds.min.z) bounds.min.z = v.z;

        if (v.x > bounds.max.x) bounds.max.x = v.x;
        if (v.y > bounds.max.y) bounds.max.y = v.y;
        if (v.z > bounds.max.z) bounds.max.z = v.z;
    }

    for (int i=0; i < 8; i++) {
        mesh->aabb[i].x = (i & 1) ? bounds.max.x : bounds.min.x;
        mesh->aabb[i].y = (i & 2) ? bounds.max.y : bounds.min.y;
        mesh->aabb[i].z = (i & 4) ? bounds.max.z : bounds.min.z;
    }

    mesh->bounds = bounds;
}

bool load_meshID(Mesh *meshModel, cnfsFileIdx_t fileIdx) {
    if (!meshModel) return false;
    *meshModel = (Mesh){0};

    FileType* file = fox_fopen(fileIdx);
    if (!file) return false;

    int verts = 0;
    int tris = 0;

    char line[128];
    while(fox_fgets(line, sizeof(line), file)) {
        if(line[0] == 'v') verts++;
        if(line[0] == 'f') tris++;
    }

    fox_rewind(file);

    meshModel->vertCount = verts;
    meshModel->triCount = tris;

    meshModel->verts = fox_malloc(sizeof(Vec3f) * verts);
    meshModel->tris = fox_malloc(sizeof(TriIndex) * tris);

    if ((verts > 0 && !meshModel->verts) || (tris > 0 && !meshModel->tris)) {
        printf("Failed to allocate mesh: verts=%d, tris=%d\n", verts, tris);

        fox_free(meshModel->verts);
        fox_free(meshModel->tris);

        meshModel->verts = NULL;
        meshModel->tris = NULL;

        fox_fclose(file);
        return false;
    }

    int vi = 0;
    int ti = 0;
    while(fox_fgets(line, sizeof(line), file)) {
        if(line[0] == 'v') {
            float x,y,z;
            sscanf(line, "v %f %f %f", &x, &y, &z);
            meshModel->verts[vi++] = (Vec3f){x, y, z};
        }


        else if(line[0] == 'f') {
            int t0, t1, t2;
            int r, g, b, a;
            int bfc;

            int result = sscanf(
                line,
                "f %d %d %d %d %d %d %d %d",
                &t0, &t1, &t2,
                &r, &g, &b, &a,
                &bfc
            );

            if(result != 8) {
                printf("Invalid face: %s\n", line);
                continue;
            }

            Color_t color = {
                (uint8_t)r,
                (uint8_t)g,
                (uint8_t)b,
                (uint8_t)a
            };

            meshModel->tris[ti].a = t0;
            meshModel->tris[ti].b = t1;
            meshModel->tris[ti].c = t2;

            meshModel->tris[ti].color = color_to_pixel(color);
            meshModel->tris[ti].bfc = bfc ? false : true;

            Vec3f face[3] = { meshModel->verts[t0], meshModel->verts[t1], meshModel->verts[t2] };
            meshModel->tris[ti].normal = computeNormal(face);
            
            float e1x = face[0].x - face[1].x;
            float e1y = face[0].y - face[1].y;
            float e1z = face[0].z - face[1].z;

            float e2x = face[1].x - face[2].x;
            float e2y = face[1].y - face[2].y;
            float e2z = face[1].z - face[2].z;

            float e3x = face[2].x - face[0].x;
            float e3y = face[2].y - face[0].y;
            float e3z = face[2].z - face[0].z;

            float edge1 = e1x*e1x + e1y*e1y + e1z*e1z;
            float edge2 = e2x*e2x + e2y*e2y + e2z*e2z;
            float edge3 = e3x*e3x + e3y*e3y + e3z*e3z;

            float biggestEdge = fmaxf(edge1, fmaxf(edge2, edge3));
            meshModel->tris[ti].size = (biggestEdge > 4.0f);
            ti++;
        }
    }

    computeMeshBounds(meshModel);
    
    fox_fclose(file);
    return true;
}

static void free_modelAnimation(MeshAnimations* animatedModel) {
    if (!animatedModel) return;

    if (animatedModel->ModelAnimations) {
        for (int i = 0; i < animatedModel->animations; i++) {
            MeshFrame* frames = animatedModel->ModelAnimations[i];

            if (frames) {
                for (int j = 0; j < animatedModel->frameCounts[i]; j++) {
                    fox_free(frames[j].ModelFrame.verts);
                    fox_free(frames[j].ModelFrame.tris);
                }

                fox_free(frames);
            }
        }
    }

    fox_free(animatedModel->ModelAnimations);
    fox_free(animatedModel->frameCounts);

    animatedModel->ModelAnimations = NULL;
    animatedModel->frameCounts = NULL;
    animatedModel->animations = 0;
}

/*
void load_sprite(Sprite_t *sprite, char *filename) {
    FileType *file = fox_fopen(filename);
    if (!file) return;

    Pixel_t *pixels;
    uint16_t width = 0;
    uint16_t height = 0;
    size_t pixel_index = 0;

    pixels = fox_malloc(width * height * sizeof(Pixel_t));

    char line[128];
    while(fox_fgets(line, sizeof(line), file)) {
        unsigned int w, h;
        if (sscanf(line, "size %u %u", &w, &h) == 2) {
            if (w == 0 || h == 0 || w > UINT16_MAX || h > UINT16_MAX || (size_t)w > SIZE_MAX / (size_t)h || (size_t)w * h > SIZE_MAX / sizeof(Pixel_t)) break;

            width = (uint16_t)w;
            height = (uint16_t)h;

            pixels = fox_malloc((size_t)width * height * sizeof(Pixel_t));
            if (!pixels) break;

            continue;
        }

        unsigned int r, g, b, a;
        if (sscanf(line, "p %u %u %u %u", &r, &g, &b, &a) == 3) {
            if (!pixels || pixel_index >= (size_t)width * height) break;
            if (r > 255 || g > 255 || b > 255) break;

            Color_t color = {
                (uint8_t)r,
                (uint8_t)g,
                (uint8_t)b,
                (uint8_t)a
            };
            pixels[pixel_index++] = color_to_pixel(color);
        }
    }
}

void load_spriteAnimation(SpriteAnimList_t *animatedSprite, char *filename) {
    if (!animatedSprite || !filename) return;

    animatedSprite->animations = NULL;
    animatedSprite->animCount = 0;

    return;
}
*/

void load_mesh(Mesh* meshModel, const char* filename, const char* cnfsFileNames[]) {
    if (!meshModel) return;

    int index = fox_findModel(filename, cnfsFileNames);

    if (index < 0) {
        printf("Model not found: %s\n", filename ? filename : "(null)");
        return;
    }

    if (!load_meshID(meshModel, (cnfsFileIdx_t)index)) printf("Failed to load model: %s\n", filename);
}

void load_modelAnimation(MeshAnimations* animatedModel, const char* filename, const char* cnfsFileNames[]) {
    if (!animatedModel || !filename) return;
    *animatedModel = (MeshAnimations){0};
    int index = fox_findModel(filename, cnfsFileNames);

    if (index < 0) {
        printf("Animation file not found: %s\n", filename);
        return;
    }

    FileType* file = fox_fopen((cnfsFileIdx_t)index);

    if (!file) {
        printf("Could not open animation: %s\n", filename);
        return;
    }

    char line[256];
    int animCount = 0;
    while (fox_fgets(line, sizeof(line), file)) {
        if (sscanf(line, "Animations %d", &animCount) == 1) break;
    }

    if (animCount <= 0) {
        printf("No animations found: %s\n", filename);
        fox_fclose(file);
        return;
    }

    animatedModel->ModelAnimations = fox_malloc(sizeof(MeshFrame*) * animCount);
    animatedModel->frameCounts = fox_malloc(sizeof(int) * animCount);

    if (!animatedModel->ModelAnimations || !animatedModel->frameCounts) {
        fox_free(animatedModel->ModelAnimations);
        fox_free(animatedModel->frameCounts);

        *animatedModel = (MeshAnimations){0};
        fox_fclose(file);
        return;
    }

    animatedModel->animations = animCount;

    for (int i = 0; i < animCount; i++) {
        animatedModel->ModelAnimations[i] = NULL;
        animatedModel->frameCounts[i] = 0;
    }

    fox_rewind(file);

    int animIndex = -1;
    int currFrame = 0;

    while (fox_fgets(line, sizeof(line), file)) {
        int frameCount;

        if (sscanf(line, "StartAnim %d", &frameCount) == 1) {
            animIndex++;
            if (animIndex >= animCount || frameCount <= 0) {
                printf("Invalid animation definition: index=%d, frames=%d\n", animIndex, frameCount);
                break;
            }
            MeshFrame* frames = fox_malloc(sizeof(MeshFrame) * frameCount);

            if (!frames) {
                printf("Failed to allocate frames for animation %d\n", animIndex);
                break;
            }

            animatedModel->ModelAnimations[animIndex] = frames;
            animatedModel->frameCounts[animIndex] = frameCount;

            for (int i = 0; i < frameCount; i++) frames[i] = (MeshFrame){0};

            currFrame = 0;
            continue;
        }

        if (strncmp(line, "EndAnim", 7) == 0) {
            currFrame = 0;
            continue;
        }

        char modelFile[257];
        int heldFrameCount;
        if (sscanf(line, "Frame %256s %d", modelFile, &heldFrameCount) == 2) {
            if (animIndex < 0 || animIndex >= animCount) continue;

            if (currFrame >= animatedModel->frameCounts[animIndex]) continue;

            MeshFrame* frame = &animatedModel->ModelAnimations[animIndex][currFrame];

            frame->heldFrameCount = heldFrameCount;

            int modelIndex = fox_findModel(modelFile, cnfsFileNames);
            if (modelIndex < 0) {
                printf("Animation frame model not found: %s\n", modelFile);
                currFrame++;
                continue;
            }

            if (!load_meshID(&frame->ModelFrame, (cnfsFileIdx_t)modelIndex)) {
                printf("Failed to load animation frame: %s\n", modelFile);
            }

            currFrame++;
        }
    }

    fox_fclose(file);
}