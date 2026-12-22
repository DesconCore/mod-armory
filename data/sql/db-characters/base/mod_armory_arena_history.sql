-- mod-armory: rated arena match history recorded by the worldserver at
-- the end of each match, read by the WoW-Armory website (match history
-- graph, opposing teams and single match report pages).
-- Safe to import on existing installs: creates the table only if it
-- does not exist yet.
CREATE TABLE IF NOT EXISTS `armory_arena_history` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `matchTime` int unsigned NOT NULL DEFAULT 0 COMMENT 'unix timestamp of the match end',
  `arenaType` tinyint unsigned NOT NULL DEFAULT 0 COMMENT '2 = 2v2, 3 = 3v3, 5 = 5v5',
  `mapId` int unsigned NOT NULL DEFAULT 0,
  `duration` int unsigned NOT NULL DEFAULT 0 COMMENT 'match duration in seconds',
  `isDraw` tinyint unsigned NOT NULL DEFAULT 0 COMMENT '1 = time-limit draw, winner/loser columns hold horde/alliance',
  `winnerTeamId` int unsigned NOT NULL DEFAULT 0,
  `winnerTeamName` varchar(255) NOT NULL DEFAULT '',
  `winnerRatingBefore` int NOT NULL DEFAULT 0,
  `winnerRatingAfter` int NOT NULL DEFAULT 0,
  `winnerRatingChange` int NOT NULL DEFAULT 0,
  `loserTeamId` int unsigned NOT NULL DEFAULT 0,
  `loserTeamName` varchar(255) NOT NULL DEFAULT '',
  `loserRatingBefore` int NOT NULL DEFAULT 0,
  `loserRatingAfter` int NOT NULL DEFAULT 0,
  `loserRatingChange` int NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`),
  KEY `winnerTeamId` (`winnerTeamId`, `matchTime`),
  KEY `loserTeamId` (`loserTeamId`, `matchTime`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
