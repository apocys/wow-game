-- GM whisper visibility: strip the "Global notify: " prefix from SMSG_NOTIFICATION
-- broadcasts so GM `notify` messages arrive as clean center-screen banners.
UPDATE `acore_string` SET `content_default` = '' WHERE `entry` = 100;
