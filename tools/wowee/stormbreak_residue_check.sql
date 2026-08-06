-- P1.5 residue sweep: after a Stormbreak match and client disconnect, the world must be
-- left clean. Any nonzero row here means a session leaked state that would poison the next run.
SELECT 'ghost_auras'     AS metric, COUNT(*) AS n FROM acore_characters.character_aura WHERE spell = 8326
UNION ALL SELECT 'instance_binds',   COUNT(*) FROM acore_characters.character_instance
UNION ALL SELECT 'instances',        COUNT(*) FROM acore_characters.instance
UNION ALL SELECT 'accounts_online',  COUNT(*) FROM acore_auth.account WHERE online = 1
UNION ALL SELECT 'chars_online',     COUNT(*) FROM acore_characters.characters WHERE online = 1
UNION ALL SELECT 'chars_off_map0',   COUNT(*) FROM acore_characters.characters WHERE map <> 0;
