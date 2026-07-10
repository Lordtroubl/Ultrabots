import os
import unreal


PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE_ROOT = os.path.join(PROJECT_ROOT, "SourceAssets")


def import_texture(source_file, destination_path, asset_name, kind, max_size):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", source_file)
    task.set_editor_property("destination_path", destination_path)
    task.set_editor_property("destination_name", asset_name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    texture = unreal.EditorAssetLibrary.load_asset(f"{destination_path}/{asset_name}")
    if not texture:
        raise RuntimeError(f"Texture import failed: {source_file}")

    texture.set_editor_property("max_texture_size", max_size)
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    if kind == "normal":
        texture.set_editor_property("srgb", False)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    elif kind == "masks":
        texture.set_editor_property("srgb", False)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    else:
        texture.set_editor_property("srgb", True)
    unreal.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False)
    return texture


def create_material(asset_name, base_color, normal, orm, tiling):
    package_path = "/Game/Art/Materials"
    asset_path = f"{package_path}/{asset_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.EditorAssetLibrary.delete_asset(asset_path)

    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        asset_name, package_path, unreal.Material, unreal.MaterialFactoryNew()
    )
    if not material:
        raise RuntimeError(f"Material creation failed: {asset_name}")

    coordinate = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureCoordinate, -760, 40
    )
    coordinate.set_editor_property("u_tiling", tiling[0])
    coordinate.set_editor_property("v_tiling", tiling[1])

    color_sample = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureSample, -470, -220
    )
    color_sample.set_editor_property("texture", base_color)

    normal_sample = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureSample, -470, 60
    )
    normal_sample.set_editor_property("texture", normal)
    normal_sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)

    orm_sample = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureSample, -470, 350
    )
    orm_sample.set_editor_property("texture", orm)
    orm_sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)

    for sample in (color_sample, normal_sample, orm_sample):
        unreal.MaterialEditingLibrary.connect_material_expressions(coordinate, "", sample, "UVs")

    unreal.MaterialEditingLibrary.connect_material_property(
        color_sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR
    )
    unreal.MaterialEditingLibrary.connect_material_property(
        normal_sample, "RGB", unreal.MaterialProperty.MP_NORMAL
    )
    unreal.MaterialEditingLibrary.connect_material_property(
        orm_sample, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION
    )
    unreal.MaterialEditingLibrary.connect_material_property(
        orm_sample, "G", unreal.MaterialProperty.MP_ROUGHNESS
    )
    unreal.MaterialEditingLibrary.connect_material_property(
        orm_sample, "B", unreal.MaterialProperty.MP_METALLIC
    )

    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False)


def main():
    floor_source = os.path.join(SOURCE_ROOT, "Textures", "MetallicFloor")
    powder_source = os.path.join(SOURCE_ROOT, "Textures", "PowderCoating", "PBR_Materials")
    processed = os.path.join(SOURCE_ROOT, "Processed")

    floor_destination = "/Game/Art/Textures/MetallicFloor"
    floor_color = import_texture(os.path.join(floor_source, "Metallic_Floor_BC.png"), floor_destination, "T_MetallicFloor_BC", "color", 2048)
    floor_normal = import_texture(os.path.join(floor_source, "Metallic_Floor_N.png"), floor_destination, "T_MetallicFloor_N", "normal", 2048)
    floor_orm = import_texture(os.path.join(processed, "Metallic_Floor_ORM.png"), floor_destination, "T_MetallicFloor_ORM", "masks", 2048)
    create_material("M_MetallicFloor", floor_color, floor_normal, floor_orm, (256.0, 256.0))

    powder_destination = "/Game/Art/Textures/PowderCoating"
    powder_materials = {
        "101": "M_PC_ChampagneGold",
        "201": "M_PC_BronzeBrown",
        "301": "M_PC_ConcreteGray",
    }
    for material_id, material_name in powder_materials.items():
        bitmap_dir = os.path.join(powder_source, f"PC-ADV-{material_id}", "2K BITMAPS")
        color = import_texture(os.path.join(bitmap_dir, f"Base_Color_PC_ADV_{material_id}.png"), powder_destination, f"T_PC_{material_id}_BC", "color", 2048)
        normal = import_texture(os.path.join(bitmap_dir, f"Normal_DirectX_PC_ADV_{material_id}.png"), powder_destination, f"T_PC_{material_id}_N", "normal", 2048)
        orm = import_texture(os.path.join(processed, f"PC_ADV_{material_id}_ORM.png"), powder_destination, f"T_PC_{material_id}_ORM", "masks", 2048)
        create_material(material_name, color, normal, orm, (3.0, 3.0))

    unreal.log("Ultrabots PBR texture and material import complete.")


if __name__ == "__main__":
    main()
