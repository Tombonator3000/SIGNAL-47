# Imports the free models (~/Assets/signal47-free, see unreal/MODELLER.md) into /Game/Free:
#   /Game/Free/<Category>/<model>/<asset>    one static mesh per model (its meshes combined), or one per
#                                            prop for a pack, with its glTF materials and PBR textures
#   Content/Free/free_models.json            the manifest for whoever places them: name, asset path,
#                                            category, licence, author, link, bounds in cm, triangles, Nanite
# gltf_prep.py has already made each model a glTF scaled to its real size with the pivot at the middle
# of its base (S47_FREE_WORK/plan.json); glTF is metres and +Y up, Interchange turns it into centimetres
# and Z up. /Game/Free is ignored by Git, as /Game/Licensed is (CC-BY and CC0 files, but big).
# Run through Tools/freemodels/import_free.sh, which runs gltf_prep.py first, then:
# UnrealEditor-Cmd Signal47.uproject -run=pythonscript -script=Tools/freemodels/import_free.py -unattended -nullrhi
# S47_FREE_ONLY=name,name imports only those models (the manifest keeps the others' rows).
import json
import os
from pathlib import Path
import sys
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from material_usage import ensure_mesh_material_usage
sys.path.insert(0, str(Path(__file__).resolve().parent))
from rt_lods import apply_configured_lods

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
WORK = os.environ.get('S47_FREE_WORK', os.path.expanduser('~/scratch-bm/Signal47-free'))
ONLY = set(filter(None, os.environ.get('S47_FREE_ONLY', '').split(',')))
ROOT = '/Game/Free'
CONTENT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())
# the cooked textures are kept to 2k (the sources stay as they came: 4k and 8k in some packs)
MAX_TEX = 2048
# models.json itself, for "no_collision_materials" (model_cfg); everything else comes through plan.json
MODELS = json.load(open(Path(__file__).resolve().parent / 'models.json', encoding='utf-8'))


def log(s):
	unreal.log_warning('S47FREE ' + s)


def pipelines():
	"""The project's glTF pipelines (DefaultGLTFAssetsPipeline + DefaultGLTFPipeline), changed in
	memory only: static meshes, a model's meshes combined into one, no animations, no Nanite here
	(set per model afterwards), the materials and textures in the model's own folder."""
	assets = unreal.load_asset('/Interchange/Pipelines/DefaultGLTFAssetsPipeline')
	gltf = unreal.load_asset('/Interchange/Pipelines/DefaultGLTFPipeline')
	# <model>/StaticMeshes, Materials, Textures: no folder per glTF scene (a pack's props share theirs)
	assets.set_editor_property('scene_name_sub_folder', False)
	assets.set_editor_property('asset_type_sub_folders', True)
	common = assets.get_editor_property('common_meshes_properties')
	common.set_editor_property('force_all_mesh_as_type', unreal.InterchangeForceMeshType.IFMT_STATIC_MESH)
	common.set_editor_property('bake_meshes', True)
	mesh = assets.get_editor_property('mesh_pipeline')
	mesh.set_editor_property('combine_static_meshes_behavior', unreal.InterchangeCombineStaticMeshesBehavior.ALL)
	mesh.set_editor_property('build_nanite', False)
	mesh.set_editor_property('import_skeletal_meshes', False)
	anim = assets.get_editor_property('animation_pipeline')
	anim.set_editor_property('import_animations', False)
	return assets, gltf


ASSETS_PIPE, GLTF_PIPE = pipelines()


def import_part(gltf_path, dest, asset_name):
	ASSETS_PIPE.set_editor_property('asset_name', asset_name)
	stack = unreal.InterchangePipelineStackOverride()
	stack.add_pipeline(ASSETS_PIPE)
	stack.add_pipeline(GLTF_PIPE)
	t = unreal.AssetImportTask()
	t.set_editor_property('filename', gltf_path)
	t.set_editor_property('destination_path', dest)
	t.set_editor_property('replace_existing', True)
	t.set_editor_property('automated', True)
	t.set_editor_property('save', True)
	t.set_editor_property('options', stack)
	tools.import_asset_tasks([t])
	return list(t.get_editor_property('imported_object_paths') or [])


def folder_bytes(path):
	n = 0
	for d, _, files in os.walk(path):
		for f in files:
			n += os.path.getsize(os.path.join(d, f))
	return n


def model_cfg(name):
	"""The model's own row in models.json, for the keys import_free.py reads there itself (plan.json carries the rest)."""
	cfg = MODELS.get(name)
	return cfg if isinstance(cfg, dict) else {}


def drop_section_collision(sm, names):
	"""models.json "no_collision_materials": the sections drawn with these material slots get no collision, in every LOD
	(the section's bEnableCollision, FMeshSectionInfo, set through the static mesh subsystem as Tools/alderetev2 and
	calichehomes_native do). With complex_collision the mesh's own triangles are what the sight, use and torch rays hit:
	glass, blinds and lamp lenses must let them through, or a window becomes a hiding place and a wall to an alien's eye.
	Walking is unchanged (the game's walker has its own wall tables). A slot matches by its slot name, imported slot name
	or material's asset name, whole names only (M_Glass is not M_GlassBlock). Returns the slot names hit, the sections
	turned off, the listed names no slot has, and any (lod, section) still colliding after the change."""
	want = {n.lower() for n in names}
	hit, found = set(), set()
	for i, slot in enumerate(sm.get_editor_property('static_materials')):
		keys = {str(slot.get_editor_property('material_slot_name')), str(slot.get_editor_property('imported_material_slot_name'))}
		mi = slot.get_editor_property('material_interface')
		if mi:
			keys.add(mi.get_name())
		match = {k for k in keys if k.lower() in want}
		if match:
			hit.add(i)
			found |= match
	# the subsystem, or one made here: get_editor_subsystem gives None in a commandlet (rt_lods.py does the same)
	S = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.new_object(unreal.StaticMeshEditorSubsystem)
	off, stuck = 0, []
	for lod in range(S.get_lod_count(sm)):
		for sec in range(sm.get_num_sections(lod)):
			if S.get_lod_material_slot(sm, lod, sec) not in hit:
				continue
			if S.is_section_collision_enabled(sm, lod, sec):
				S.enable_section_collision(sm, False, lod, sec)
				off += 1
			if S.is_section_collision_enabled(sm, lod, sec):
				stuck.append((lod, sec))
	found_l = {k.lower() for k in found}
	return sorted(found), off, [n for n in names if n.lower() not in found_l], stuck


def finish_mesh(sm, nanite, full_uv=False, complex_collision=False, no_collision=()):
	if complex_collision:
		# a building the player walks into (the school): its own triangles are its collision, no convex hull round the whole
		sm.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
	ns = sm.get_editor_property('nanite_settings')
	if ns.get_editor_property('enabled') != nanite:
		ns.set_editor_property('enabled', nanite)
		sm.set_editor_property('nanite_settings', ns)
	if full_uv:
		# UVs in metres over a whole building (tiling textures): 32-bit, not the halves that smear them
		# (the editor subsystem is not there in a commandlet: the scripting library is)
		lib = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.EditorStaticMeshLibrary
		bs = lib.get_lod_build_settings(sm, 0)
		bs.set_editor_property('use_full_precision_u_vs', True)
		lib.set_lod_build_settings(sm, 0, bs)
	dropped = None
	if no_collision:
		# after the settings above that rebuild the mesh, so its sections are the ones that are saved
		try:
			dropped = drop_section_collision(sm, no_collision)
		except Exception as e:
			dropped = e
	# Native rows/scatter draw these models through ISM; Nanite adds a second usage.
	# Compile before cook, which cannot repair missing permutations at runtime.
	usage = ensure_mesh_material_usage(sm)
	assert all(row["after"] for row in usage), usage
	eal.save_loaded_asset(sm)
	return dropped


def tris_of(sm):
	try:
		return sm.get_num_triangles(0)
	except Exception:
		return -1


def trim_uses(folder):
	"""The packages of the model's own folder, outside <folder>/Trim, that the kept trim meshes use (their materials, and those
	materials' textures), followed through the asset registry: they stay when the rest of the folder is deleted, or the kept
	trim meshes would point at nothing (PACKAGE-GAS-TRIM-20261114 review)."""
	ar = unreal.AssetRegistryHelpers.get_asset_registry()
	opts = unreal.AssetRegistryDependencyOptions()
	todo = [p.split('.')[0] for p in eal.list_assets(folder + '/Trim', recursive=True, include_folder=False)]
	seen, keep = set(todo), set()
	while todo:
		for dep in ar.get_dependencies(todo.pop(), opts) or []:
			d = str(dep)
			if d in seen or not d.startswith(folder + '/'):
				continue
			seen.add(d)
			if not d.startswith(folder + '/Trim/'):
				keep.add(d)
			todo.append(d)
	return keep


plan = json.load(open(os.path.join(WORK, 'plan.json')))
manifest_path = os.path.join(CONTENT, 'Free', 'free_models.json')
old = {}
if ONLY and os.path.isfile(manifest_path):
	old = {m['asset']: m for m in json.load(open(manifest_path))['models']}
rows = [m for m in old.values() if m['name'] not in ONLY]
trims = {}
if ONLY and os.path.isfile(manifest_path):
	trims = {k: v for k, v in json.load(open(manifest_path)).get('trims', {}).items() if k not in ONLY or os.environ.get('S47_FREE_KEEP_TRIM') == '1'}
failed = []
for entry in plan:
	name = entry['name']
	if ONLY and name not in ONLY:
		continue
	if 'error' in entry:
		failed.append(name)
		log('FAIL %s: %s' % (name, entry['error']))
		continue
	folder = '%s/%s/%s' % (ROOT, entry['category'], name)
	# afresh: a model's assets are its own folder's. S47_FREE_KEEP_TRIM=1 keeps the trim (its manifest entry above) and so
	# its meshes under <folder>/Trim: deleting the whole folder took them and left the entry pointing at nothing
	# (PACKAGE-GAS-TRIM-20261114: the gas station's 11 trim meshes, 13 November, asked for in vain in every package since)
	keep_trim = os.environ.get('S47_FREE_KEEP_TRIM') == '1' and name in trims and not entry.get('trim')
	if eal.does_directory_exist(folder):
		if keep_trim:
			# what the kept trim meshes use outside Trim/ (materials, textures) stays too; the import below imports over it
			uses = trim_uses(folder)
			for path in eal.list_assets(folder, recursive=True, include_folder=False):
				if not path.startswith(folder + '/Trim/') and path.split('.')[0] not in uses:
					eal.delete_asset(path)
			if uses:
				log('KEEP %s: %d assets outside Trim/ that the kept trim meshes use: %s' % (name, len(uses), ', '.join(sorted(uses))))
		else:
			eal.delete_directory(folder)
	if keep_trim:
		gone = [g for g, r in trims[name]['meshes'].items() if r.get('asset') and not eal.does_asset_exist(r['asset'].split('.')[0])]
		if gone:
			# the trim is kept for its hidden rows (they need no mesh, and hide an old part with its collision even when the town
			# patches are rejected); its cut rows whose meshes are not here are loaded only if present (AS47Props::ApplyTrim), and
			# S47CookCoverage fails unless a composed town patch takes their part out
			log('WARN %s: S47_FREE_KEEP_TRIM, but %d trim meshes are not here (%s): their rows stay, cut them again (trim_web.py)' % (name, len(gone), ', '.join(sorted(gone))))
	for part in entry['parts']:
		try:
			paths = import_part(part['gltf'], folder, part['asset'])
		except Exception as e:
			paths = []
			log('FAIL %s: %s' % (part['asset'], e))
		meshes = []
		for p in paths:
			a = eal.load_asset(p)
			if isinstance(a, unreal.StaticMesh):
				meshes.append(a)
			elif isinstance(a, unreal.Texture2D):
				if a.get_editor_property('max_texture_size') == 0 or a.get_editor_property('max_texture_size') > MAX_TEX:
					a.set_editor_property('max_texture_size', MAX_TEX)
					eal.save_loaded_asset(a)
		if not meshes:
			failed.append(part['asset'])
			log('FAIL %s: no static mesh (%d objects)' % (part['asset'], len(paths)))
			continue
		if len(meshes) > 1:
			log('WARN %s: %d meshes, not combined' % (part['asset'], len(meshes)))
		no_collision = list(model_cfg(name).get('no_collision_materials') or [])
		cleared = []
		for sm in meshes:
			dropped = finish_mesh(sm, part['nanite'], entry.get('full_uv', False), entry.get('complex_collision', False), no_collision)
			if dropped is None:
				continue
			if isinstance(dropped, Exception):
				failed.append(sm.get_name() + ' (no_collision_materials)')
				log('FAIL %s: no_collision_materials not applied, the slots still collide: %s' % (sm.get_path_name(), dropped))
				continue
			found, off, missing, stuck = dropped
			cleared += found
			log('NOCOLLIDE %s: %d sections off, slots %s' % (sm.get_path_name(), off, ', '.join(found) or 'none'))
			if missing:
				log('WARN %s: no_collision_materials %s match no material slot' % (sm.get_path_name(), ', '.join(missing)))
			if stuck:
				failed.append(sm.get_name() + ' (no_collision_materials)')
				log('FAIL %s: %d sections still collide after the change: %s' % (sm.get_path_name(), len(stuck), stuck))
		sm = meshes[0]
		box = sm.get_bounding_box()
		lo, hi = box.min, box.max
		rows.append({
			'name': name, 'asset': sm.get_path_name(), 'category': entry['category'],
			'title': entry['title'], 'licence': entry['licence'], 'author': entry['author'], 'link': entry['link'],
			'bounds_cm': {'min': [round(lo.x, 1), round(lo.y, 1), round(lo.z, 1)], 'max': [round(hi.x, 1), round(hi.y, 1), round(hi.z, 1)],
				'size': [round(hi.x - lo.x, 1), round(hi.y - lo.y, 1), round(hi.z - lo.z, 1)]},
			'tris': tris_of(sm), 'nanite': part['nanite'], 'scale': round(entry['scale'], 6),
			'materials': len(sm.get_editor_property('static_materials')),
		})
		if no_collision:
			# the slots whose sections were made collision-free (only on models that list some)
			rows[-1]['no_collision'] = sorted(set(cleared))
		apply_configured_lods(sm, rows[-1])
		log('OK %s %s tris %d size %s cm%s' % (entry['category'], sm.get_path_name(), rows[-1]['tris'], rows[-1]['bounds_cm']['size'], ' NANITE' if part['nanite'] else ''))
	# the exported meshes it replaces, cut (trim_web.py): the default glTF import, as the web's own
	# geometry came in, one static mesh per g<id>; S47Props swaps them in, keeping their materials
	if entry.get('trim'):
		tdir = folder + '/Trim'
		got = {}
		mesh = ASSETS_PIPE.get_editor_property('mesh_pipeline')
		mesh.set_editor_property('combine_static_meshes_behavior', unreal.InterchangeCombineStaticMeshesBehavior.DO_NOT_COMBINE)
		ASSETS_PIPE.set_editor_property('asset_name', '')
		for f in entry['trim']['files']:
			stack = unreal.InterchangePipelineStackOverride()
			stack.add_pipeline(ASSETS_PIPE)
			stack.add_pipeline(GLTF_PIPE)
			t = unreal.AssetImportTask()
			t.set_editor_property('filename', f)
			t.set_editor_property('destination_path', tdir)
			t.set_editor_property('replace_existing', True)
			t.set_editor_property('automated', True)
			t.set_editor_property('save', True)
			t.set_editor_property('options', stack)
			tools.import_asset_tasks([t])
		mesh.set_editor_property('combine_static_meshes_behavior', unreal.InterchangeCombineStaticMeshesBehavior.ALL)
		for path in eal.list_assets(tdir, recursive=True):
			m = eal.load_asset(path)
			if isinstance(m, unreal.StaticMesh) and m.get_name() in entry['trim']['report']:
				for k in range(len(m.get_editor_property('static_materials'))):
					m.set_material(k, eal.load_asset('/Engine/EngineMaterials/DefaultMaterial'))
				ns = m.get_editor_property('nanite_settings')
				ns.set_editor_property('enabled', False)
				m.set_editor_property('nanite_settings', ns)
				m.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
				eal.save_loaded_asset(m)
				got[m.get_name()] = m.get_path_name()
		trims[name] = {'group': entry['trim']['group'], 'meshes': {g: dict(r, asset=got.get(g, '')) for g, r in entry['trim']['report'].items()}}
		log('TRIM %s: %d meshes (%d hidden), %d imported' % (name, len(entry['trim']['report']), sum(1 for r in entry['trim']['report'].values() if r.get('hidden')), len(got)))
	disk = folder_bytes(os.path.join(CONTENT, 'Free', entry['category'], name))
	for r in rows:
		if r['name'] == name:
			r['folder_mb'] = round(disk / 1e6, 1)
	log('SIZE %s %.1f MB' % (name, disk / 1e6))

rows.sort(key=lambda r: (r['category'], r['asset']))
os.makedirs(os.path.dirname(manifest_path), exist_ok=True)
json.dump({'_doc': 'Made by Tools/freemodels/import_free.py. Bounds in Unreal centimetres, pivot at the middle of the base (min z 0). CC BY 4.0 models must stay credited (Source/Signal47/Private/S47FreeCredits.inl, CREDITS.txt).',
	'models': rows, 'trims': trims}, open(manifest_path, 'w'), indent=1)
log('done: %d assets, %d failed %s, %.0f MB in Content/Free' % (len(rows), len(failed), failed, folder_bytes(os.path.join(CONTENT, 'Free')) / 1e6))
