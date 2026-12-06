-- MorphDeck M0: help rows for .morphdeck commands (SPEC-M0 §4.8).
-- `security` is ENFORCED, not documentation: ChatCommandNode::LoadCommandMap overrides the compiled permission
-- with this value (0 player, 2 gamemaster, 3 administrator).
DELETE FROM `command` WHERE `name` IN ('morphdeck', 'morphdeck status', 'morphdeck grant', 'morphdeck reset');
INSERT INTO `command` (`name`, `security`, `help`) VALUES
('morphdeck', 0, 'Syntax: .morphdeck\r\nShow your MorphDeck status. Same as .morphdeck status.'),
('morphdeck status', 0, 'Syntax: .morphdeck status [$playerName]\r\nShow deck size, fragments and Wind Curl energy. Players see their own status; a GM or the console may name another character.'),
('morphdeck grant', 2, 'Syntax: .morphdeck grant $card [$playerName]\r\nGrant a MorphDeck card (e.g. purrli) to yourself or to the named character, online or offline. Granting an owned card changes nothing.'),
('morphdeck reset', 3, 'Syntax: .morphdeck reset [$playerName]\r\nDelete all MorphDeck cards and fragments of yourself or the named character and refill Wind Curl energy. Quest status is not touched; use .quest remove 900301 for that.');
