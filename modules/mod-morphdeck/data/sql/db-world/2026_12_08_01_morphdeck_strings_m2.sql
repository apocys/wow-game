-- MorphDeck M2: Wind Curl and deck strings (SPEC-00 §5, ids 20-23 and 30-35), deck page text, deck command help.
-- Strings must match morphdeck_text.h fallbacks exactly.
DELETE FROM `module_string` WHERE `module` = 'mod-morphdeck' AND `id` IN (20, 21, 22, 23, 30, 31, 32, 33, 34, 35);
INSERT INTO `module_string` (`module`, `id`, `string`) VALUES
('mod-morphdeck', 20, '|cff66ccffMorphDeck|r: not enough Wind Curl energy ({}/{} needed).'),
('mod-morphdeck', 21, '|cff66ccffMorphDeck|r: Wind Curl! Energy {}/{}.'),
('mod-morphdeck', 22, '|cff66ccffMorphDeck|r: you receive the Wind Curl.'),
('mod-morphdeck', 23, '|cff66ccffMorphDeck|r: your bags are full. Ask Warden Bramblewick for your Wind Curl.'),
('mod-morphdeck', 30, 'Show me my Morphdeck.'),
('mod-morphdeck', 31, 'I lost my Wind Curl.'),
('mod-morphdeck', 32, 'Back.'),
('mod-morphdeck', 33, 'Morphdeck {}/{} - Wind Curl energy {}/{}'),
('mod-morphdeck', 34, '[{}] {} - {}'),
('mod-morphdeck', 35, '[{}] ??? - undiscovered');

DELETE FROM `npc_text` WHERE `ID` = 900401;
INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(900401, 'Every bond leaves a card in the deck, and every card remembers.', 'Every bond leaves a card in the deck, and every card remembers.', 0, 0, 1);

-- `security` is enforced (overrides the compiled permission); 0 = player.
DELETE FROM `command` WHERE `name` = 'morphdeck deck';
INSERT INTO `command` (`name`, `security`, `help`) VALUES
('morphdeck deck', 0, 'Syntax: .morphdeck deck\r\nList the 12 MorphDeck card slots (owned or undiscovered) and your Wind Curl energy.');
