-- Base de donnees SmartCool Parking
CREATE DATABASE IF NOT EXISTS smartcool;
USE smartcool;

CREATE TABLE IF NOT EXISTS temperature (
  id INT AUTO_INCREMENT PRIMARY KEY,
  valeur DECIMAL(4,1) NOT NULL,
  humidite DECIMAL(4,1),
  horodatage TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS occupation (
  id INT AUTO_INCREMENT PRIMARY KEY,
  place TINYINT NOT NULL,
  etat ENUM('libre','occupee') NOT NULL,
  horodatage TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS evenements (
  id INT AUTO_INCREMENT PRIMARY KEY,
  type VARCHAR(30) NOT NULL,   -- barriere, ventilateur, alerte
  detail VARCHAR(100),
  horodatage TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Compte pour Node-RED (a creer avec VOTRE mot de passe, ne pas le mettre ici) :
-- CREATE USER 'nodered'@'localhost' IDENTIFIED BY '<mot_de_passe>';
-- GRANT SELECT, INSERT ON smartcool.* TO 'nodered'@'localhost';
-- FLUSH PRIVILEGES;
