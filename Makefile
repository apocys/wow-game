.PHONY: build-assets build-animations build-wowee-catalog build-acore-sql morphdeck-wowee-all morphdeck-wowee-verify

build-assets:
	python3 scripts/morphdeck-wowee/build_assets.py
	python3 scripts/morphdeck-wowee/validate_gltf.py dist/assets/purrli_clean_sample.glb | tee docs/morphdeck-wowee/evidence/P3/gltf-validation.json

build-animations:
	python3 scripts/morphdeck-wowee/build_animations.py

build-wowee-catalog:
	python3 scripts/morphdeck-wowee/generate_catalog.py

build-acore-sql:
	python3 scripts/morphdeck-wowee/generate_sql.py

morphdeck-wowee-verify:
	python3 scripts/morphdeck-wowee/verify_outputs.py

morphdeck-wowee-all:
	scripts/morphdeck-wowee/build_all.sh
