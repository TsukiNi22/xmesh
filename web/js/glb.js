/* The GLB files of xmesh: one mesh, float attributes, 32 bit indices, one texture per primitive */
"use strict";

window.xmesh = window.xmesh || {};

(function (xmesh) {
    const JSON_CHUNK = 0x4e4f534a;
    const BIN_CHUNK = 0x004e4942;
    const TYPES = { 5121: Uint8Array, 5125: Uint32Array, 5126: Float32Array };
    const SIZES = { SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4 };

    /* ArrayBuffer -> {scaled, primitives: [{positions, normals, uvs, colors, indices, image, points}]} */
    async function parseGlb(buffer) {
        const view = new DataView(buffer);

        if (buffer.byteLength < 20 || view.getUint32(0, true) !== 0x46546c67) throw new Error("not a GLB file");

        let json = null;
        let bin = null;

        for (let at = 12; at + 8 <= buffer.byteLength;) {
            const size = view.getUint32(at, true);
            const type = view.getUint32(at + 4, true);

            if (type === JSON_CHUNK) json = JSON.parse(new TextDecoder().decode(new Uint8Array(buffer, at + 8, size)));
            if (type === BIN_CHUNK) bin = at + 8;
            at += 8 + size;
        }
        if (!json) throw new Error("not a GLB file");

        const data = index => {
            const accessor = json.accessors[index];
            const part = json.bufferViews[accessor.bufferView];

            /* Every view of the writer is 4 bytes aligned */
            return new TYPES[accessor.componentType](buffer, bin + (part.byteOffset || 0), accessor.count * SIZES[accessor.type]);
        };
        const image = async material => {
            const info = material && material.pbrMetallicRoughness && material.pbrMetallicRoughness.baseColorTexture;

            if (!info) return null;

            const source = json.images[json.textures[info.index].source];
            const part = json.bufferViews[source.bufferView];
            const bytes = new Uint8Array(buffer, bin + (part.byteOffset || 0), part.byteLength);

            return createImageBitmap(new Blob([bytes], { type: source.mimeType }));
        };

        const primitives = [];

        for (const mesh of json.meshes || []) {
            for (const primitive of mesh.primitives) {
                const at = primitive.attributes;

                primitives.push({
                    positions: data(at.POSITION),
                    normals: at.NORMAL === undefined ? null : data(at.NORMAL),
                    uvs: at.TEXCOORD_0 === undefined ? null : data(at.TEXCOORD_0),
                    colors: at.COLOR_0 === undefined ? null : data(at.COLOR_0),
                    indices: primitive.indices === undefined ? null : data(primitive.indices),
                    image: await image((json.materials || [])[primitive.material]),
                    points: primitive.mode === 0,
                });
            }
        }
        return { scaled: Boolean(json.asset.extras && json.asset.extras.scaled), primitives };
    }

    xmesh.parseGlb = parseGlb;
})(window.xmesh);
