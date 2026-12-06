-- MorphDeck M0: player-facing strings (SPEC-00 §5, ids 1-11). Must match morphdeck_text.h fallbacks exactly.
DELETE FROM `module_string` WHERE `module` = 'mod-morphdeck' AND `id` IN (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11);
INSERT INTO `module_string` (`module`, `id`, `string`) VALUES
('mod-morphdeck', 1, '|cff66ccffMorphDeck|r is active on this realm. Seek Warden Bramblewick, or type .morphdeck deck.'),
('mod-morphdeck', 2, '|cff66ccffMorphDeck|r: {} bonded. Deck {}/{}. Fragment unlocked: {}.'),
('mod-morphdeck', 3, '|cff66ccffMorphDeck|r: {}''s resonance is already part of your deck.'),
('mod-morphdeck', 4, 'MorphDeck: Deck {}/{}, fragments {}, Wind Curl energy {}/{}.'),
('mod-morphdeck', 5, 'MorphDeck: your deck is still loading, try again in a moment.'),
('mod-morphdeck', 6, 'MorphDeck: {} granted to {}.'),
('mod-morphdeck', 7, 'MorphDeck: {} already owns {}.'),
('mod-morphdeck', 8, 'MorphDeck: deck reset for {}.'),
('mod-morphdeck', 9, 'MorphDeck: character ''{}'' not found.'),
('mod-morphdeck', 10, 'MorphDeck: a character name is required from the console.'),
('mod-morphdeck', 11, 'MorphDeck is disabled on this realm.');
